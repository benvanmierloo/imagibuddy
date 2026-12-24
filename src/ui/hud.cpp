#include "ui/hud.h"

#include <stdio.h>
#include <string.h>

#include "core/meter.h"
#include "ui/icons.h"
#include "ui/theme.h"

namespace hud {

namespace {

constexpr int SCR_W = 320;
constexpr int BAR_Y = -12;          // top corners sit off-screen; 26 px (y 0..25) show
constexpr int BAR_H = 38;
constexpr int CY = HEIGHT / 2;      // visible centre line (screen y)
constexpr int LOCAL = -BAR_Y;       // screen y -> bar-local y

// Right cluster: 4 meters x a 46 px slot (12 px icon + 2 px gap + 30 x 8 px bar, 2 px spare
// at the end) + 3 x 6 px. The slot is the old heart meter's width, so the cluster, the left
// cluster and the name truncation are exactly as before.
constexpr int ICON_W = 12;
constexpr int TRACK_W = 30;
constexpr int TRACK_H = 8;
constexpr int TRACK_X = ICON_W + 2;                         // track x inside a slot
constexpr int METER_W = 46;
constexpr int METER_GAP = 6;
constexpr int RIGHT_W = 4 * METER_W + 3 * METER_GAP;        // 202
constexpr int PAD = 6;
constexpr int RIGHT_X = SCR_W - PAD - RIGHT_W;              // 112
constexpr int LEFT_X = PAD;
constexpr int LEFT_W = RIGHT_X - PAD - LEFT_X;              // 100
constexpr int GAP = 4;
constexpr int NAME_MIN = 36;

constexpr uint32_t HOP_STEP_MS = 300;                       // one hop: up 150 ms, down 150 ms
constexpr uint32_t HOP_PERIOD_MS = 3 * HOP_STEP_MS + 3000;  // three hops, then a 3 s pause

lv_obj_t* s_bar = nullptr;
lv_obj_t* s_name = nullptr;
lv_obj_t* s_age = nullptr;
lv_obj_t* s_badge = nullptr;
lv_obj_t* s_badgeLbl = nullptr;
lv_obj_t* s_icon[4];
lv_obj_t* s_track[4];
lv_obj_t* s_fill[4];
lv_obj_t* s_tap[4];                         // each meter's touch area (D7): transparent, above the bar
MeterTapFn s_tapFn = nullptr;

int8_t s_fillPx[4] = {-1, -1, -1, -1};    // cached fill length; -1 = never painted
int8_t s_level[4] = {-1, -1, -1, -1};     // cached MeterLevel; -1 = never painted
bool s_low[4] = {false, false, false, false};
uint32_t s_lowSince[4];
int8_t s_hop[4] = {0, 0, 0, 0};
uint32_t s_now = 0;
char s_badgeKeep[32] = "";                  // what setBadge set (the flash restores it)
char s_badgeShown[32] = "";                 // what the badge shows (the label's own text may end in "...")
uint32_t s_flashUntil = 0;                  // 0 = no flash showing

const lv_image_dsc_t* const NEED_ICON[4] = {&icon_need_hunger_12, &icon_need_thirst_12,
                                            &icon_need_fun_12, &icon_need_clean_12};

constexpr uint32_t LEVEL_COLOR[3] = {theme::METER_LOW, theme::METER_MID, theme::METER_OK};   // by MeterLevel

int textW(const char* s, const lv_font_t* f) {
  if (!s || !*s) return 0;
  lv_point_t sz;
  lv_text_get_size(&sz, s, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return sz.x;
}

lv_obj_t* label(lv_obj_t* parent, const lv_font_t* f) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_add_style(l, &theme::topBarText, 0);
  lv_obj_set_style_text_font(l, f, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
  lv_label_set_text(l, "");   // a new label says "Text"
  lv_obj_set_flag(l, LV_OBJ_FLAG_CLICKABLE, false);
  return l;
}

// Name, age and badge share the left cluster. The name takes whatever the age
// and badge leave (so it shrinks first); the others keep their natural width.
void relayout() {
  if (!s_bar) return;
  const char* name = lv_label_get_text(s_name);
  const char* age = lv_label_get_text(s_age);
  const char* badge = s_badgeShown;
  const int nameFull = textW(name, theme::font14());
  const int ageFull = textW(age, theme::font12());
  const int badgeFull = textW(badge, theme::font12());
  // The name keeps at least a few letters (it shrinks first, down to NAME_MIN);
  // then the badge, then the age take what is left, clipped with "..." if need be.
  // Nothing ever reaches the fixed meters.
  const int nameMin = nameFull < NAME_MIN ? nameFull : NAME_MIN;
  int room = LEFT_W - nameMin;
  int badgeW = 0, ageW = 0;
  if (badgeFull && room > GAP + 12) { badgeW = badgeFull + 12; if (badgeW > room - GAP) badgeW = room - GAP; room -= GAP + badgeW; }
  if (ageFull && room > GAP + 6) { ageW = ageFull; if (ageW > room - GAP) ageW = room - GAP; room -= GAP + ageW; }
  int nameW = nameFull;
  if (nameW > nameMin + room) nameW = nameMin + room;

  const int nh = lv_font_get_line_height(theme::font14());
  const int ah = lv_font_get_line_height(theme::font12());
  // A flashed badge (a room's name) has the whole left cluster for its moment: the name and age
  // hide (their size and text stay as they were: a LONG_DOT label rewrites its text to fit its width).
  const bool flash = s_flashUntil && badgeFull;
  lv_obj_set_flag(s_name, LV_OBJ_FLAG_HIDDEN, flash);
  if (flash) lv_obj_add_flag(s_age, LV_OBJ_FLAG_HIDDEN);
  else if (ageFull) lv_obj_remove_flag(s_age, LV_OBJ_FLAG_HIDDEN);
  if (flash) {
    badgeW = badgeFull + 12 < LEFT_W ? badgeFull + 12 : LEFT_W;
    lv_obj_set_size(s_badge, badgeW, 16);
    lv_obj_set_pos(s_badge, LEFT_X, LOCAL + CY - 8);
    lv_obj_set_size(s_badgeLbl, badgeW - 12, ah);
    lv_obj_center(s_badgeLbl);
    return;
  }
  lv_obj_set_size(s_name, nameW, nh);
  lv_obj_set_pos(s_name, LEFT_X, LOCAL + CY - nh / 2);
  int x = LEFT_X + nameW;
  if (badgeW) {   // the badge sits right after the name, then the age
    lv_obj_set_size(s_badge, badgeW, 16);
    lv_obj_set_pos(s_badge, x + GAP, LOCAL + CY - 8);
    lv_obj_set_size(s_badgeLbl, badgeW - 12, ah);   // one line: a long badge ends in "...", it never wraps
    lv_obj_center(s_badgeLbl);
    x += GAP + badgeW;
  }
  if (ageW) {
    lv_obj_set_size(s_age, ageW + 1, ah);
    lv_obj_set_pos(s_age, x + GAP, LOCAL + CY - ah / 2 + 1);
  }
}

// A plain bar-sized object with no children: no theme style, no touches, no scrolling.
// remove_style_all drops local pos / size too, so they are set after.
lv_obj_t* barObj(lv_obj_t* parent, int x, int w) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, LOCAL + CY - TRACK_H / 2);
  lv_obj_set_size(o, w, TRACK_H);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_flag(o, LV_OBJ_FLAG_CLICKABLE, false);   // taps fall through to the scene
  return o;
}

// Meter i's touch area: its slot plus half of the gaps on each side (the first starts 3 px before its
// slot, the last runs to the screen edge), so the row has no dead strip between the meters.
void tapArea(int i, int& x, int& w) {
  x = RIGHT_X + i * (METER_W + METER_GAP) - METER_GAP / 2;
  w = i == 3 ? SCR_W - x : METER_W + METER_GAP;
}

void onMeterPress(lv_event_t* e) {
  if (s_tapFn) s_tapFn((int)(intptr_t)lv_event_get_user_data(e));
}

void setText(lv_obj_t* l, const char* t) {
  const char* now = lv_label_get_text(l);
  if (!t) t = "";
  if (strcmp(now, t) != 0) lv_label_set_text(l, t);
}

}  // namespace

void build(lv_obj_t* screen) {
  s_bar = lv_obj_create(screen);
  lv_obj_remove_style_all(s_bar);   // drops local pos/size too: set after
  lv_obj_add_style(s_bar, &theme::topBar, 0);
  lv_obj_set_pos(s_bar, 0, BAR_Y);
  lv_obj_set_size(s_bar, SCR_W, BAR_H);
  lv_obj_set_scrollable(s_bar, false);
  lv_obj_set_flag(s_bar, LV_OBJ_FLAG_CLICKABLE, false);   // taps fall through to the scene

  s_name = label(s_bar, theme::font14());
  s_age = label(s_bar, theme::font12());
  s_badge = lv_obj_create(s_bar);
  lv_obj_remove_style_all(s_badge);
  lv_obj_set_style_bg_opa(s_badge, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_badge, theme::col(theme::SUN), 0);
  lv_obj_set_style_radius(s_badge, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_scrollable(s_badge, false);
  lv_obj_set_flag(s_badge, LV_OBJ_FLAG_CLICKABLE, false);
  s_badgeLbl = lv_label_create(s_badge);
  lv_obj_set_style_text_font(s_badgeLbl, theme::font12(), 0);
  lv_obj_set_style_text_color(s_badgeLbl, theme::col(theme::SUN_INK), 0);
  lv_label_set_long_mode(s_badgeLbl, LV_LABEL_LONG_MODE_DOTS);
  lv_label_set_text(s_badgeLbl, "");
  lv_obj_add_flag(s_age, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(s_badge, LV_OBJ_FLAG_HIDDEN);

  for (int i = 0; i < 4; i++) {
    const int gx = RIGHT_X + i * (METER_W + METER_GAP);
    s_icon[i] = lv_image_create(s_bar);
    lv_image_set_src(s_icon[i], NEED_ICON[i]);
    lv_obj_set_pos(s_icon[i], gx, LOCAL + CY - ICON_W / 2);
    // Track + fill: plain objects without children, created once; only the fill's
    // width / colour / hidden flag change afterwards (the bar itself never takes touches).
    s_track[i] = barObj(s_bar, gx + TRACK_X, TRACK_W);
    lv_obj_add_style(s_track[i], &theme::meterTrack, 0);   // day / night colour comes from the theme
    s_fill[i] = barObj(s_bar, gx + TRACK_X, TRACK_W);          // after the track: draws over it
    lv_obj_set_style_bg_opa(s_fill[i], LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_fill[i], TRACK_H / 2, 0);
    lv_obj_add_flag(s_fill[i], LV_OBJ_FLAG_HIDDEN);        // until the first setNeeds paints it
  }
  // The meters' touch areas last: above the bar and its icons, a pressed meter takes the touch (D7).
  for (int i = 0; i < 4; i++) {
    int x, w;
    tapArea(i, x, w);
    lv_obj_t* o = lv_obj_create(screen);
    lv_obj_remove_style_all(o);                         // transparent: nothing to draw or invalidate
    lv_obj_set_pos(o, x, 0);
    lv_obj_set_size(o, w, TAP_H);
    lv_obj_set_flag(o, LV_OBJ_FLAG_SCROLLABLE, false);
    lv_obj_set_flag(o, LV_OBJ_FLAG_CLICKABLE, true);
    lv_obj_add_event_cb(o, onMeterPress, LV_EVENT_PRESSED, (void*)(intptr_t)i);
    s_tap[i] = o;
  }
  relayout();
}

void onMeterTap(MeterTapFn fn) { s_tapFn = fn; }

#ifdef DEBUG_KEYS
void debugMeterCentre(int meter, int& x, int& y) {
  int tx, w;
  tapArea(meter < 0 ? 0 : meter > 3 ? 3 : meter, tx, w);
  x = tx + w / 2;
  y = TAP_H / 2;
}
#endif

void setName(const char* name) { if (s_bar) { setText(s_name, name); relayout(); } }

Rect nameRect() {
  int x, w;
  tapArea(0, x, w);
  return Rect{0, 0, (int16_t)x, (int16_t)TAP_H};
}

void setNameHeld(bool held) {
  static bool s_held = false;
  if (!s_bar || held == s_held) return;
  s_held = held;
  if (held) lv_obj_set_style_text_color(s_name, theme::col(theme::PINK_DEEP), 0);
  else lv_obj_remove_local_style_prop(s_name, LV_STYLE_TEXT_COLOR, 0);   // back to the bar's day / night colour
}

void setAge(const char* age) {
  if (!s_bar) return;
  setText(s_age, age);
  const bool on = age && *age;
  if (on) lv_obj_remove_flag(s_age, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(s_age, LV_OBJ_FLAG_HIDDEN);
  relayout();
}

void setVisible(bool visible) {
  if (!s_bar) return;
  if (visible) lv_obj_remove_flag(s_bar, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
  for (int i = 0; i < 4; i++) {   // a hidden bar takes no touches either (the egg screen)
    if (visible) lv_obj_remove_flag(s_tap[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(s_tap[i], LV_OBJ_FLAG_HIDDEN);
  }
}

namespace {
void showBadge(const char* badge) {
  snprintf(s_badgeShown, sizeof(s_badgeShown), "%s", badge ? badge : "");
  setText(s_badgeLbl, badge);
  const bool on = badge && *badge;
  if (on) lv_obj_remove_flag(s_badge, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(s_badge, LV_OBJ_FLAG_HIDDEN);
  relayout();
}
}  // namespace

void setBadge(const char* badge) {
  if (!s_bar) return;
  snprintf(s_badgeKeep, sizeof(s_badgeKeep), "%s", badge ? badge : "");
  s_flashUntil = 0;
  showBadge(s_badgeKeep);
}

void flashBadge(const char* text, uint32_t ms) {
  if (!s_bar || s_badgeKeep[0]) return;   // "school" (or any set badge) stays
  const uint32_t now = lv_tick_get();
  s_flashUntil = (now + ms) ? now + ms : 1;
  showBadge(text);
}

void setNeeds(const uint8_t v[4], uint8_t lowThreshold) {
  if (!s_bar) return;
  for (int i = 0; i < 4; i++) {
    // The fill's length and colour change only when the pixel width or the level does
    // (a point of Hunger is ~0.3 px, so the bar moves about every 13 min).
    const int px = meterFillPx(v[i], TRACK_W);
    if (px != s_fillPx[i]) {
      if (px == 0) lv_obj_add_flag(s_fill[i], LV_OBJ_FLAG_HIDDEN);   // empty: only the track shows
      else {
        lv_obj_set_width(s_fill[i], px);
        if (s_fillPx[i] <= 0) lv_obj_remove_flag(s_fill[i], LV_OBJ_FLAG_HIDDEN);
      }
      s_fillPx[i] = (int8_t)px;
    }
    const MeterLevel lv = meterLevel(v[i], lowThreshold);
    if ((int8_t)lv != s_level[i]) {
      lv_obj_set_style_bg_color(s_fill[i], theme::col(LEVEL_COLOR[(int)lv]), 0);
      s_level[i] = (int8_t)lv;
    }
    const bool low = v[i] < lowThreshold;
    if (low && !s_low[i]) s_lowSince[i] = s_now;   // the hop starts from the first frame it is low
    if (!low && s_low[i] && s_hop[i] != 0) { s_hop[i] = 0; lv_obj_set_style_translate_y(s_icon[i], 0, 0); }
    s_low[i] = low;
  }
}

void tick(uint32_t now) {
  s_now = now;
  if (!s_bar) return;
  if (s_flashUntil && (int32_t)(lv_tick_get() - s_flashUntil) >= 0) {   // the flash is over
    s_flashUntil = 0;
    showBadge(s_badgeKeep);
  }
  for (int i = 0; i < 4; i++) {
    int8_t y = 0;
    if (s_low[i]) {
      const uint32_t ph = (now - s_lowSince[i]) % HOP_PERIOD_MS;
      if (ph < 3 * HOP_STEP_MS) {
        const uint32_t k = ph % HOP_STEP_MS;                  // 0..299: up, then down
        const int up = (int)(k < HOP_STEP_MS / 2 ? k : HOP_STEP_MS - k);   // 0..150
        y = (int8_t)-((up * 2 + HOP_STEP_MS / 4) / (HOP_STEP_MS / 2));     // 0, -1, -2, -1, 0
      }
    }
    if (y != s_hop[i]) { s_hop[i] = y; lv_obj_set_style_translate_y(s_icon[i], y, 0); }
  }
}

}  // namespace hud
