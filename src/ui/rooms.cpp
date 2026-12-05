#include "ui/rooms.h"

#include "core/text.h"
#include "render/draw.h"
#include "ui.h"
#include "ui/hud.h"
#include "ui/icons.h"
#include "ui/theme.h"

#ifdef DEBUG_KEYS
#include <Arduino.h>
#endif

namespace rooms {

namespace {

constexpr int SCR_W = 320, SCR_H = 240;

// Slide or switch (world-rooms "Room change is smooth or instant", design Risks): the slide is
// kept only if every frame renders in under ~45 ms and the whole slide takes under 400 ms.
// Measured on the board (grove-and-rooms 1.3, 2026-12-05, Grove <-> Kitchen and the other
// neighbours, SLIDE_MS 300): every slide frame redraws the whole screen and took 140-158 ms
// (mean ~150 ms), so a slide showed only 3-4 frames and finished 470-540 ms after the tap.
// Both limits fail by far, so rooms change instantly: go() forces LV_ANIM_OFF whatever `anim`
// says. To measure again, set SLIDE true and use the DEBUG_KEYS ']' / '[' keys.
constexpr bool SLIDE = false;
constexpr uint32_t SLIDE_MS = 300;      // the tileview's scroll animation when SLIDE (LVGL: 400 ms a tile)

constexpr uint32_t NAME_MS = 1200;      // the room's name in the badge (D4c)
constexpr uint32_t TAB_GUARD_MS = 180;  // a resistive contact bounce must not move two rooms

// Tabs (D2): 32 x 56 px pills at the screen edges, y 86-142: a chevron over the neighbour's picture.
constexpr int TAB_W = 32, TAB_H = 56, TAB_Y = 86;
constexpr int CHEV_H = 18;              // the chevron's band at the top of the tab
constexpr int ICON = 20;

// Dots (D2): centred at y 30, just below the top bar.
constexpr int DOT = 7, DOT_STEP = 12, DOT_CY = 30;

const lv_image_dsc_t* const PICTURE[COUNT] = {&icon_moon, &icon_soap, &icon_house, &icon_bowl, &icon_ball};
const TextId NAME[COUNT] = {TextId::RoomBedroom, TextId::RoomBathroom, TextId::RoomGrove, TextId::RoomKitchen,
                            TextId::RoomGames};
// Placeholder backdrops (story 3 draws the real rooms); the Grove's is its scene.
const uint32_t BACKDROP[COUNT] = {theme::LAVENDER, theme::SKY_CANDY, 0, theme::PEACH, theme::PLAY_PINK};

struct Tab {
  lv_obj_t* pill;
  lv_obj_t* img;
  int dir;   // -1 left, +1 right
};

Tab s_tab[2];
lv_obj_t* s_dot[COUNT];
// Shared styles (one each, not per-object local styles: heap): the tab pill, its pressed
// colour, a dot and the current room's dot (LV_STATE_CHECKED).
lv_style_t s_tabStyle, s_tabPressed, s_dotStyle, s_dotOn;
int s_cur = GROVE;
bool s_nav = true;   // navigation allowed: tabs + dots shown (setNavVisible)
uint32_t s_lastTab = 0;
ChangeFn s_onChange = nullptr;

void chevronDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  const int dir = (int)(intptr_t)lv_event_get_user_data(e);
  const int cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;
  const uint16_t ink = 0x28A5;   // theme::INK in RGB565
  for (int k = 0; k < 2; k++) {  // 2 px thick
    const int tip = cx + 3 * dir - k * dir, back = cx - 3 * dir - k * dir;   // the tip points the way it goes
    draw::line(dc, back, cy - 6, tip, cy, ink);
    draw::line(dc, tip, cy, back, cy + 6, ink);
  }
}

void paint() {
  // Tabs: the inward one only at the ends; each shows the neighbour it leads to.
  for (Tab& t : s_tab) {
    const int to = s_cur + t.dir;
    const bool on = to >= 0 && to < COUNT;
    if (on) lv_image_set_src(t.img, PICTURE[to]);
    draw::show(t.pill, on && s_nav);
  }
  for (int i = 0; i < COUNT; i++) {
    lv_obj_set_state(s_dot[i], LV_STATE_CHECKED, i == s_cur);
    draw::show(s_dot[i], s_nav);
  }
}

void onTab(lv_event_t* e) {
  if (!s_nav) return;   // (hidden objects take no press; belt and braces)
  const uint32_t now = lv_tick_get();
  if (s_lastTab && now - s_lastTab < TAB_GUARD_MS) return;
  s_lastTab = now ? now : 1;
  const Tab* t = static_cast<const Tab*>(lv_event_get_user_data(e));
  const int to = s_cur + t->dir;
  if (to < 0 || to >= COUNT) return;
  go(to, true);
  hud::flashBadge(tr(NAME[s_cur]), NAME_MS);   // the name on arrival by the child's choice (D4c)
#ifdef DEBUG_KEYS
  Serial.printf("[rooms] tab -> %d, badge \"%s\"\n", s_cur, tr(NAME[s_cur]));
#endif
}

void buildTab(Tab& t, lv_obj_t* parent, int dir) {
  t.dir = dir;
  t.pill = lv_obj_create(parent);
  lv_obj_remove_style_all(t.pill);
  lv_obj_set_pos(t.pill, dir < 0 ? 0 : SCR_W - TAB_W, TAB_Y);
  lv_obj_set_size(t.pill, TAB_W, TAB_H);
  lv_obj_add_style(t.pill, &s_tabStyle, 0);
  lv_obj_add_style(t.pill, &s_tabPressed, LV_STATE_PRESSED);
  lv_obj_set_flag(t.pill, LV_OBJ_FLAG_SCROLLABLE, false);
  lv_obj_set_scrollbar_mode(t.pill, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_flag(t.pill, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_add_event_cb(t.pill, onTab, LV_EVENT_PRESSED, &t);

  lv_obj_t* chev = draw::obj(t.pill, 0, 4, TAB_W, CHEV_H);   // not clickable: the press is the pill's
  lv_obj_add_event_cb(chev, chevronDraw, LV_EVENT_DRAW_MAIN, (void*)(intptr_t)dir);
  t.img = lv_image_create(t.pill);
  lv_obj_set_flag(t.img, LV_OBJ_FLAG_CLICKABLE, false);
  lv_image_set_src(t.img, PICTURE[GROVE]);
  lv_obj_set_pos(t.img, (TAB_W - ICON) / 2, 4 + CHEV_H + 4);
}

#ifdef DEBUG_KEYS
// --- story-1 measurement: per-frame render time and total time of a room change (slide or instant) ---
constexpr int MAX_FRAMES = 40;
bool s_meas = false, s_measSlide = false, s_endSeen = false, s_drew = false;
uint32_t s_t0 = 0, s_endUs = 0, s_frameT0 = 0;
uint16_t s_frameMs10[MAX_FRAMES];   // 0.1 ms units
int s_nFrames = 0;

void onDisp(lv_event_t* e) {
  if (!s_meas) return;
  switch (lv_event_get_code(e)) {
    case LV_EVENT_REFR_START: s_frameT0 = micros(); s_drew = false; break;
    case LV_EVENT_RENDER_START: s_drew = true; break;
    case LV_EVENT_REFR_READY: {
      if (s_drew && s_nFrames < MAX_FRAMES) {
        const uint32_t us = micros() - s_frameT0;
        s_frameMs10[s_nFrames++] = (uint16_t)(us / 100 > 65535 ? 65535 : us / 100);
      }
      if (!s_endSeen) break;
      // The frame after SCROLL_END shows the final position: the slide is over.
      const uint32_t total = micros() - s_t0;
      s_meas = false;
      uint32_t maxMs10 = 0, sum = 0;
      for (int i = 0; i < s_nFrames; i++) {
        Serial.printf("[rooms] frame %d %u.%u ms\n", i + 1, s_frameMs10[i] / 10, s_frameMs10[i] % 10);
        if (s_frameMs10[i] > maxMs10) maxMs10 = s_frameMs10[i];
        sum += s_frameMs10[i];
      }
      Serial.printf("[rooms] %s total %lu ms (scroll end at %lu ms), %d frames, max %lu.%lu ms, mean %lu.%lu ms\n",
                    s_measSlide ? "slide" : "switch", (unsigned long)(total / 1000), (unsigned long)((s_endUs - s_t0) / 1000), s_nFrames,
                    (unsigned long)(maxMs10 / 10), (unsigned long)(maxMs10 % 10),
                    (unsigned long)(s_nFrames ? sum / s_nFrames / 10 : 0),
                    (unsigned long)(s_nFrames ? sum / s_nFrames % 10 : 0));
      break;
    }
    default: break;
  }
}
#endif

void onScroll(lv_event_t* e) {
  const lv_event_code_t c = lv_event_get_code(e);
  if (c == LV_EVENT_SCROLL_BEGIN) {
    // An animated scroll hands its lv_anim_t over before it starts: set our duration.
    lv_anim_t* a = static_cast<lv_anim_t*>(lv_event_get_param(e));
    if (a) lv_anim_set_duration(a, SLIDE_MS);
  }
#ifdef DEBUG_KEYS
  else if (c == LV_EVENT_SCROLL_END && s_meas && !s_endSeen) {
    s_endSeen = true;
    s_endUs = micros();
  }
#endif
}

#ifdef DEBUG_KEYS
lv_obj_t* s_probe = nullptr;
constexpr int PROBE_X = 245, PROBE_Y = 150, PROBE_W = 28;   // right of the pet box (x 85-235), left of the tab

void onProbe(lv_event_t* e) {
  const lv_event_code_t c = lv_event_get_code(e);
  if (c == LV_EVENT_PRESSED) Serial.println("[rooms] probe: PRESSED reached the Grove tile object");
  else if (c == LV_EVENT_CLICKED) Serial.println("[rooms] probe: CLICKED reached the Grove tile object");
}
#endif

}  // namespace

void build(lv_obj_t* overlay) {
  lv_style_init(&s_tabStyle);
  lv_style_set_radius(&s_tabStyle, 12);
  lv_style_set_bg_opa(&s_tabStyle, LV_OPA_COVER);
  lv_style_set_bg_color(&s_tabStyle, theme::col(theme::CREAM));
  lv_style_set_border_width(&s_tabStyle, 2);
  lv_style_set_border_side(&s_tabStyle, LV_BORDER_SIDE_BOTTOM);
  lv_style_set_border_color(&s_tabStyle, theme::rim(theme::CREAM));
  lv_style_set_border_opa(&s_tabStyle, LV_OPA_COVER);
  lv_style_init(&s_tabPressed);
  lv_style_set_bg_color(&s_tabPressed, theme::rim(theme::CREAM));
  lv_style_init(&s_dotStyle);
  lv_style_set_radius(&s_dotStyle, LV_RADIUS_CIRCLE);
  lv_style_set_bg_opa(&s_dotStyle, LV_OPA_COVER);
  lv_style_set_bg_color(&s_dotStyle, theme::col(theme::CREAM));
  lv_style_set_border_width(&s_dotStyle, 1);
  lv_style_set_border_color(&s_dotStyle, theme::rim(theme::PINK_DEEP));
  lv_style_set_border_opa(&s_dotStyle, LV_OPA_COVER);
  lv_style_init(&s_dotOn);
  lv_style_set_bg_color(&s_dotOn, theme::col(theme::PINK_DEEP));

  for (int i = 0; i < COUNT; i++) {
    if (i == GROVE) continue;
    lv_obj_t* b = draw::obj(ui::roomTile(i), 0, 0, SCR_W, SCR_H);   // not clickable: presses fall through
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b, theme::col(BACKDROP[i]), 0);
  }
  buildTab(s_tab[0], overlay, -1);
  buildTab(s_tab[1], overlay, +1);
  const int x0 = SCR_W / 2 - ((COUNT - 1) * DOT_STEP) / 2 - DOT / 2;
  for (int i = 0; i < COUNT; i++) {
    s_dot[i] = draw::obj(overlay, x0 + i * DOT_STEP, DOT_CY - DOT / 2, DOT, DOT);
    lv_obj_add_style(s_dot[i], &s_dotStyle, 0);
    lv_obj_add_style(s_dot[i], &s_dotOn, LV_STATE_CHECKED);
  }
  lv_obj_add_event_cb(ui::tileview(), onScroll, LV_EVENT_SCROLL_BEGIN, nullptr);
#ifdef DEBUG_KEYS
  lv_obj_add_event_cb(ui::tileview(), onScroll, LV_EVENT_SCROLL_END, nullptr);
  lv_display_t* d = lv_display_get_default();
  lv_display_add_event_cb(d, onDisp, LV_EVENT_REFR_START, nullptr);
  lv_display_add_event_cb(d, onDisp, LV_EVENT_RENDER_START, nullptr);
  lv_display_add_event_cb(d, onDisp, LV_EVENT_REFR_READY, nullptr);
  s_probe = draw::obj(ui::groveTile(), PROBE_X, PROBE_Y, PROBE_W, PROBE_W);
  lv_obj_set_style_bg_opa(s_probe, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_probe, lv_color_hex(0xff00ff), 0);
  lv_obj_set_flag(s_probe, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_add_event_cb(s_probe, onProbe, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(s_probe, onProbe, LV_EVENT_CLICKED, nullptr);
  draw::show(s_probe, false);
#endif
  s_cur = GROVE;
  paint();
}

void onChange(ChangeFn fn) { s_onChange = fn; }

void go(int i, bool anim) {
  if (i < 0) i = 0;
  if (i >= COUNT) i = COUNT - 1;
  const int from = s_cur;
  if (i == from) return;
  s_cur = i;
  const bool slide = anim && SLIDE;
#ifdef DEBUG_KEYS
  s_meas = true; s_measSlide = slide; s_endSeen = false; s_nFrames = 0; s_t0 = micros();
#endif
  lv_tileview_set_tile_by_index(ui::tileview(), (uint32_t)i, 0, slide ? LV_ANIM_ON : LV_ANIM_OFF);
  paint();
  if (s_onChange) s_onChange(from, i);
}

int current() { return s_cur; }

void setNavVisible(bool on) {
  if (on == s_nav) return;
  s_nav = on;
  paint();
}

#ifdef DEBUG_KEYS
lv_obj_t* debugProbe(bool show, int& cx, int& cy) {
  cx = PROBE_X + PROBE_W / 2;
  cy = PROBE_Y + PROBE_W / 2;
  if (s_probe) draw::show(s_probe, show);
  return s_probe;
}

void debugTabCentre(bool right, int& cx, int& cy) {
  cx = right ? SCR_W - TAB_W / 2 : TAB_W / 2;
  cy = TAB_Y + TAB_H / 2;
}
#endif

}  // namespace rooms
