#include "ui/actionbar.h"

#include <stdio.h>

#include "ui/theme.h"

namespace actionbar {

namespace {

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;
constexpr int HIT_H = SCREEN_H - TOP;
constexpr int MIN_W = 56, MIN_H = 44;   // touch-controls: every button's touch area at least this big

enum class Look : uint8_t { Normal, Resting, NotNow };

struct Slot {
  uint8_t id;
  uint8_t pages;        // ActionDef.pages (minus pages it overflowed)
  lv_obj_t* hit;
  lv_obj_t* circle;
  lv_obj_t* img;
  lv_obj_t* arc;        // the rest ring (ActionDef.rests), else null
  lv_obj_t* dot;        // the marker dot (ActionDef.marker), else null: a child of `hit`, hidden until setMarker(true)
  uint32_t bgHex;
  int16_t x, w;         // the hit container's place now (a button on several pages moves on setPage)
  uint8_t restStep;     // last step set (REST_STEPS = ready)
  bool available;       // false = "not now"
  Look look;            // the look painted now
  bool shown;
  bool nudgePending;    // nudge() asked; tick() starts it on the loop clock
  uint32_t nudgeAt;     // loop clock at the wiggle's start (0 = none running)
  int8_t dx;            // translate_x shown now
};
Slot s_slot[MAX_SLOTS];
int s_n = 0;
int s_page = -1;
bool s_visible = true;
int16_t s_reserve[MAX_PAGES] = {};
lv_obj_t* s_widget[MAX_PAGES] = {};   // a page's reserved-strip widget (setWidget)
lv_event_cb_t s_onPress = nullptr;
bool s_marker = false;   // the marker dot's state (setMarker); build() recreates the dot hidden and resets it

// The marker dot sits on the circle's top-right rim, a little outside it so it clears the face: its right
// edge 2 px past the circle's, its top 3 px above the circle's (still inside the hit box, which clips children).
constexpr int MARKER_DX = CIRCLE - MARKER + 2;                        // from the circle's left edge
constexpr int MARKER_Y = CIRCLE_CY - CIRCLE / 2 - TOP - 3;            // in the hit container (>= 0)
static_assert(MARKER_Y >= 0, "the marker dot must stay inside the hit container");

constexpr uint32_t NUDGE_MS = 300;
constexpr lv_opa_t ICON_GREY = LV_OPA_80;   // a resting icon: recoloured 80 % toward REST_GREY_ICON

lv_color_t pale(lv_color_t c) { return lv_color_mix(theme::col(theme::NOT_NOW_PALE), c, theme::NOT_NOW_MIX); }

// The one painter for the three looks (normal, resting, not now): the circle's bg, its pressed shade
// and the rim, the icon's recolour, the ring. Plain colour swaps on props seeded at build (no opacity:
// the circle has children; no new local props: no realloc). Called only when the look changes.
void paint(Slot& s, Look look) {
#ifdef DEBUG_KEYS
  if (s.look != look) printf("[actionbar] id %u look %s\n", (unsigned)s.id, look == Look::NotNow ? "not-now" : look == Look::Resting ? "resting" : "normal");
#endif
  s.look = look;
  lv_color_t b, r;
  switch (look) {
    case Look::Resting: b = theme::col(theme::REST_GREY); r = theme::col(theme::REST_GREY_RIM); break;
    case Look::NotNow:  b = pale(theme::col(s.bgHex));    r = pale(theme::rim(s.bgHex));         break;
    default:            b = theme::col(s.bgHex);          r = theme::rim(s.bgHex);               break;
  }
  lv_obj_set_style_bg_color(s.circle, b, 0);
  lv_obj_set_style_bg_color(s.circle, lv_color_darken(b, LV_OPA_20), LV_STATE_PRESSED);
  lv_obj_set_style_border_color(s.circle, r, 0);
  if (s.img) {   // the image has no children: a recolour is a per-pixel blend, no layer
    lv_obj_set_style_image_recolor(s.img, theme::col(look == Look::NotNow ? theme::NOT_NOW_PALE : theme::REST_GREY_ICON), 0);
    const lv_opa_t opa = look == Look::NotNow ? theme::NOT_NOW_MIX : look == Look::Resting ? ICON_GREY : (lv_opa_t)LV_OPA_TRANSP;
    lv_obj_set_style_image_recolor_opa(s.img, opa, 0);
  }
  if (s.arc) lv_obj_set_hidden(s.arc, look != Look::Resting);
}

void refresh(Slot& s) {
  const Look want = !s.available ? Look::NotNow : s.restStep < REST_STEPS ? Look::Resting : Look::Normal;
  if (want != s.look) paint(s, want);
}

Slot* find(uint8_t id) {
  for (int i = 0; i < s_n; i++) if (s_slot[i].id == id) return &s_slot[i];
  return nullptr;
}

// The hit container is the clickable object (user_data = the action id); it forwards its pressed state
// to the circle so the visible bubble sinks and darkens while the finger is down, and passes the press
// edge on to the caller's onPress. One callback per button (each event callback is a heap allocation).
void onHit(lv_event_t* e) {
  const lv_event_code_t code = lv_event_get_code(e);
  if (code != LV_EVENT_PRESSED && code != LV_EVENT_RELEASED && code != LV_EVENT_PRESS_LOST) return;
  Slot* s = find((uint8_t)(intptr_t)lv_event_get_user_data(e));
  if (!s) return;
  if (code == LV_EVENT_PRESSED) {
    lv_obj_add_state(s->circle, LV_STATE_PRESSED);
    if (s_onPress) s_onPress(e);
  } else {
    lv_obj_remove_state(s->circle, LV_STATE_PRESSED);
  }
}

// Where slot k sits on page p: {x, w} of its hit container, the page's buttons spread evenly in list
// order over the row minus the page's reserved strip. False if it isn't on that page.
bool placeOn(int k, int p, int16_t& x, int16_t& w) {
  const uint8_t bit = onPage(p);
  if (!(s_slot[k].pages & bit)) return false;
  int n = 0, i = 0;
  for (int j = 0; j < s_n; j++) {
    if (!(s_slot[j].pages & bit)) continue;
    if (j < k) i++;
    n++;
  }
  const int r = s_reserve[p], span = SCREEN_W - r;
  const int x0 = r + i * span / n, x1 = r + (i + 1) * span / n;   // exact tiling: no overlap, no gap
  x = (int16_t)x0;
  w = (int16_t)(x1 - x0);
  return true;
}

// Move a slot's hit container (and centre its circle + ring in it). Only when the place changes: the
// pos / size props exist from build, so this overwrites them (no allocation).
void moveSlot(Slot& s, int16_t x, int16_t w) {
  if (s.x == x && s.w == w) return;
  s.x = x;
  s.w = w;
  lv_obj_set_pos(s.hit, x, TOP);
  lv_obj_set_size(s.hit, w, HIT_H);
  lv_obj_set_pos(s.circle, (w - CIRCLE) / 2, CIRCLE_CY - CIRCLE / 2 - TOP);
  if (s.arc) lv_obj_set_pos(s.arc, (w - RING) / 2, CIRCLE_CY - RING / 2 - TOP);
  if (s.dot) lv_obj_set_pos(s.dot, (w - CIRCLE) / 2 + MARKER_DX, MARKER_Y);   // the animals button is 96 px wide on one page and 160 on the other
}

void applyShown(Slot& s) {
  const bool on = s_visible && s_page >= 0 && (s.pages & onPage(s_page));
  if (on == s.shown) return;
  s.shown = on;
  lv_obj_set_hidden(s.hit, !on);
  if (!on) lv_obj_remove_state(s.circle, LV_STATE_PRESSED);   // hidden mid-press (a game starting): no stuck sink
}

// The reserved-strip widgets follow their page and the bar's visibility (a hidden object takes no touches).
void applyWidgets() {
  for (int p = 0; p < MAX_PAGES; p++)
    if (s_widget[p]) lv_obj_set_hidden(s_widget[p], !(s_visible && s_page == p));
}

}  // namespace

void setWidget(int page, lv_obj_t* widget) {
  if (page < 0 || page >= MAX_PAGES) return;
  if (s_widget[page] && s_widget[page] != widget) lv_obj_set_hidden(s_widget[page], true);
  s_widget[page] = widget;
  applyWidgets();
}

void reserveLeft(int page, int px) {
  if (page < 0 || page >= MAX_PAGES) return;
  s_reserve[page] = (int16_t)(px < 0 ? 0 : px > SCREEN_W - MIN_W ? SCREEN_W - MIN_W : px);
}

Rect reservedRect(int page) {
  if (page < 0 || page >= MAX_PAGES || !s_reserve[page]) return Rect{0, 0, 0, 0};
  return Rect{0, (int16_t)TOP, s_reserve[page], (int16_t)HIT_H};
}

void build(lv_obj_t* screen, const ActionDef* defs, int n, lv_event_cb_t onPress) {
  if (n > MAX_SLOTS) {
    printf("[actionbar] too many actions in the list (%d), building %d\n", n, MAX_SLOTS);
    n = MAX_SLOTS;
  }
  int perPage[MAX_PAGES] = {};
  s_onPress = onPress;
  s_n = 0;
  s_page = -1;   // (a setPage() before build showed nothing): the first setPage() after it always applies
  s_marker = false;   // a rebuild makes every dot hidden again: the cache must say so, or setMarker(true) would be ignored
  for (int i = 0; i < n; i++) {
    const ActionDef& d = defs[i];
    uint8_t pages = d.pages;
    for (int p = 0; p < MAX_PAGES; p++) {
      if (!(pages & onPage(p))) continue;
      if (perPage[p] >= MAX_PER_PAGE) {   // the seventh on a page: an error, and it is left off that page
        printf("[actionbar] page %d: too many actions, showing the first %d (id %u left off)\n", p, MAX_PER_PAGE, (unsigned)d.id);
        pages &= (uint8_t)~onPage(p);
        continue;
      }
      perPage[p]++;
    }
    if (!pages) continue;
    if (find(d.id)) { printf("[actionbar] duplicate id %u: skipped\n", (unsigned)d.id); continue; }

    lv_obj_t* hit = lv_obj_create(screen);
    lv_obj_remove_style_all(hit);   // drops local pos/size too (LVGL 9 stores them as styles): set after
    lv_obj_set_pos(hit, 0, TOP);
    lv_obj_set_size(hit, MIN_W, HIT_H);
    lv_obj_set_scrollable(hit, false);
    lv_obj_set_clickable(hit, true);
    lv_obj_set_hidden(hit, true);   // setPage() shows a page

    lv_obj_t* c = lv_obj_create(hit);
    lv_obj_remove_style_all(c);
    lv_obj_add_style(c, &theme::btnCircle, 0);
    lv_obj_add_style(c, &theme::btnPressed, LV_STATE_PRESSED);
    lv_obj_add_style(c, &theme::btnLatched, LV_STATE_CHECKED);
    lv_obj_set_size(c, CIRCLE, CIRCLE);
    lv_obj_set_pos(c, 0, 0);
    lv_obj_set_clickable(c, false);
    lv_obj_set_scrollable(c, false);
    lv_obj_set_style_translate_x(c, 0, 0);   // seeded: nudge() only overwrites it (a new local prop reallocs)

    lv_obj_t* img = nullptr;
    if (d.icon) {
      img = lv_image_create(c);
      lv_image_set_src(img, d.icon);
      lv_obj_align(img, LV_ALIGN_CENTER, 0, -1);   // the 3 px rim sits below the icon's optical centre
      lv_obj_set_clickable(img, false);
      lv_obj_set_style_image_recolor(img, theme::col(theme::REST_GREY_ICON), 0);   // seeded (rest / not now overwrite)
      lv_obj_set_style_image_recolor_opa(img, LV_OPA_TRANSP, 0);
    }

    // The rest ring (need-pacing D5): a child of the hit container, NOT of the circle (the circle has
    // a child, so no layered styles on it; and the ring must not sink with the pressed circle).
    // Hidden until setRest(); no knob, not clickable (presses land on the hit container).
    lv_obj_t* arc = nullptr;
    if (d.rests) {
      arc = lv_arc_create(hit);
      lv_obj_remove_style_all(arc);   // drops the theme + local size/pos: set after
      lv_obj_set_size(arc, RING, RING);
      lv_obj_set_pos(arc, 0, 0);
      lv_obj_set_clickable(arc, false);
      lv_obj_set_scrollable(arc, false);
      lv_arc_set_rotation(arc, 270);    // 0 degrees = 12 o'clock; angles grow clockwise
      lv_arc_set_bg_angles(arc, 0, 360);
      lv_arc_set_angles(arc, 0, 0);
      lv_obj_set_style_arc_width(arc, 3, LV_PART_MAIN);
      lv_obj_set_style_arc_color(arc, theme::col(theme::INK), LV_PART_MAIN);
      lv_obj_set_style_arc_opa(arc, LV_OPA_20, LV_PART_MAIN);   // low-contrast track (a per-primitive blend, no layer)
      lv_obj_set_style_arc_width(arc, 3, LV_PART_INDICATOR);
      lv_obj_set_style_arc_color(arc, theme::ringFor(d.bgHex)   /* in colour on the grey circle */, LV_PART_INDICATOR);
      lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_INDICATOR);
      lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
      lv_obj_set_hidden(arc, true);
    }

    // The marker dot (every-animal-alive D9): a plain solid dot, a child of the hit container and NOT of the
    // circle (the circle has children, and the dot must not sink with the pressed circle). Created last, so it
    // draws over the circle and the face. No opacity, no children, no shadow; not clickable (presses land on the
    // hit container). Hidden until setMarker(true); only one button may carry it.
    lv_obj_t* dot = nullptr;
    if (d.marker) {
      bool taken = false;
      for (int j = 0; j < s_n; j++) taken = taken || s_slot[j].dot;
      if (taken) printf("[actionbar] id %u: a marker is already built, skipped\n", (unsigned)d.id);
      else {
        dot = lv_obj_create(hit);
        lv_obj_remove_style_all(dot);   // drops the theme + local size/pos: set after
        lv_obj_set_size(dot, MARKER, MARKER);
        lv_obj_set_pos(dot, 0, MARKER_Y);
        lv_obj_set_clickable(dot, false);
        lv_obj_set_scrollable(dot, false);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, theme::col(theme::PINK_DEEP), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_hidden(dot, true);   // = s_marker (false), reset above
      }
    }

    lv_obj_add_event_cb(hit, onHit, LV_EVENT_ALL, (void*)(intptr_t)d.id);

    Slot& s = s_slot[s_n++];
    s = {d.id, pages, hit, c, img, arc, dot, d.bgHex, -1, -1, REST_STEPS, true, Look::Resting, false, false, 0, 0};
    paint(s, Look::Normal);
  }

  // Place each button on its first page, and log every page's touch boxes (each >= 56 x 44).
  for (int k = 0; k < s_n; k++)
    for (int p = 0; p < MAX_PAGES; p++) {
      int16_t x, w;
      if (placeOn(k, p, x, w)) { moveSlot(s_slot[k], x, w); break; }
    }
  for (int p = 0; p < MAX_PAGES; p++) {
    if (!perPage[p]) continue;
    printf("[actionbar] page %d:", p);
    if (s_reserve[p]) printf(" widget 0-%d", s_reserve[p] - 1);
    for (int k = 0; k < s_n; k++) {
      int16_t x, w;
      if (!placeOn(k, p, x, w)) continue;
      printf(" id %u %d-%d (%dx%d)%s", (unsigned)s_slot[k].id, x, x + w - 1, w, HIT_H, w < MIN_W || HIT_H < MIN_H ? " TOO SMALL" : "");
    }
    printf("\n");
  }
}

void setPage(int p) {
  if (p < 0 || p >= MAX_PAGES || p == s_page) return;
  s_page = p;
  for (int k = 0; k < s_n; k++) {
    Slot& s = s_slot[k];
    int16_t x, w;
    if (placeOn(k, p, x, w)) moveSlot(s, x, w);
    applyShown(s);
  }
  applyWidgets();
  printf("[actionbar] page %d\n", p);
}

int page() { return s_page; }

void setIcon(uint8_t id, const lv_image_dsc_t* icon) {
  Slot* s = find(id);
  if (s && s->img && icon) lv_image_set_src(s->img, icon);   // a local image recolour (resting) stays on the image
}

lv_obj_t* circle(uint8_t id) {
  Slot* s = find(id);
  return s ? s->circle : nullptr;
}

void setLatched(uint8_t id, bool latched) {
  Slot* s = find(id);
  if (!s) return;
  if (latched) lv_obj_add_state(s->circle, LV_STATE_CHECKED);
  else lv_obj_remove_state(s->circle, LV_STATE_CHECKED);
}

void setVisible(bool visible) {
  if (visible == s_visible) return;
  s_visible = visible;
  for (int k = 0; k < s_n; k++) applyShown(s_slot[k]);
  applyWidgets();
}

void setRest(uint8_t id, uint8_t step) {
  Slot* s = find(id);
  if (!s) return;
  if (!s->arc) {
    static bool logged = false;
    if (!logged) { logged = true; printf("[actionbar] setRest: button %u has no rest ring\n", (unsigned)id); }
    return;
  }
  if (step > REST_STEPS) step = REST_STEPS;
  if (step == s->restStep) return;   // LVGL only on a step change (coarse invalidation)
  s->restStep = step;
#ifdef DEBUG_KEYS
  printf("[actionbar] id %u rest step %u/%u\n", (unsigned)id, (unsigned)step, (unsigned)REST_STEPS);
#endif
  if (step < REST_STEPS) lv_arc_set_angles(s->arc, 0, step * (360 / REST_STEPS));
  refresh(*s);
}

void setMarker(bool on) {
  if (on == s_marker) return;   // LVGL only on a change
  lv_obj_t* dot = nullptr;
  for (int k = 0; k < s_n && !dot; k++) dot = s_slot[k].dot;
  if (!dot) {
    static bool logged = false;
    if (!logged) { logged = true; printf("[actionbar] setMarker: no button carries a marker\n"); }
    return;
  }
  s_marker = on;
#ifdef DEBUG_KEYS
  printf("[actionbar] marker %s\n", on ? "on" : "off");
#endif
  lv_obj_set_hidden(dot, !on);
}

bool marker() { return s_marker; }

void setAvailable(uint8_t id, bool on) {
  Slot* s = find(id);
  if (!s || s->available == on) return;
  s->available = on;
  refresh(*s);
}

bool available(uint8_t id) {
  const Slot* s = find(id);
  return !s || s->available;
}

void nudge(uint8_t id) {
  Slot* s = find(id);
  if (s) s->nudgePending = true;
}

void tick(uint32_t now) {
  static const int8_t WIGGLE[4] = {-2, 2, -2, 0};   // one per quarter of NUDGE_MS
  for (int i = 0; i < s_n; i++) {
    Slot& s = s_slot[i];
    if (s.nudgePending) { s.nudgePending = false; s.nudgeAt = now ? now : 1; }   // (a press mid-wiggle restarts it)
    if (!s.nudgeAt) continue;
    const uint32_t t = now - s.nudgeAt;
    int8_t dx = 0;
    if (t < NUDGE_MS) dx = WIGGLE[t * 4 / NUDGE_MS];
    else s.nudgeAt = 0;
    if (dx != s.dx) { s.dx = dx; lv_obj_set_style_translate_x(s.circle, dx, 0); }
  }
}

Rect hitRect(uint8_t id) {
  const Slot* s = find(id);
  return s && s->shown ? Rect{s->x, (int16_t)TOP, s->w, (int16_t)HIT_H} : Rect{0, 0, 0, 0};
}

int count() { return s_n; }

int idsOnPage(int p, uint8_t* out, int max) {
  int n = 0;
  if (p < 0 || p >= MAX_PAGES) return 0;
  for (int k = 0; k < s_n && n < max; k++)
    if (s_slot[k].pages & onPage(p)) out[n++] = s_slot[k].id;
  return n;
}

}  // namespace actionbar
