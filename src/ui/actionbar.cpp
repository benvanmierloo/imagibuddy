#include "ui/actionbar.h"

#include <stdio.h>

#include "ui/theme.h"

namespace actionbar {

namespace {

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

struct Slot {
  uint8_t id;
  Rect hit;
  lv_obj_t* circle;
  lv_obj_t* img;
  uint32_t bgHex;
  lv_obj_t* arc;        // the rest ring (ActionDef.rests), else null
  uint8_t restStep;     // last step shown (REST_STEPS = normal)
  bool nudgePending;    // nudge() asked; tick() starts it on the loop clock
  uint32_t nudgeAt;     // loop clock at the wiggle's start (0 = none running)
  int8_t dx;            // translate_x shown now
};
Slot s_slot[MAX_ACTIONS];
int s_n = 0;

constexpr uint32_t NUDGE_MS = 300;
constexpr lv_opa_t ICON_GREY = LV_OPA_80;   // a resting icon: recoloured 80 % toward REST_GREY_ICON

// The circle's colours for the normal or the resting (greyed-out) look: bg, its pressed shade, the rim.
// Plain colour swaps, no opacity (the circle has a child).
void paintCircle(const Slot& s, bool resting) {
  const lv_color_t b = resting ? theme::col(theme::REST_GREY) : theme::col(s.bgHex);
  lv_obj_set_style_bg_color(s.circle, b, 0);
  lv_obj_set_style_bg_color(s.circle, lv_color_darken(b, LV_OPA_20), LV_STATE_PRESSED);
  lv_obj_set_style_border_color(s.circle, resting ? theme::col(theme::REST_GREY_RIM) : theme::rim(s.bgHex), 0);
}

// The hit container is the clickable object; it forwards its pressed state to
// the circle so the visible bubble sinks and darkens while the finger is down.
void forwardPress(lv_event_t* e) {
  lv_obj_t* circle = static_cast<lv_obj_t*>(lv_event_get_user_data(e));
  switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED:    lv_obj_add_state(circle, LV_STATE_PRESSED); break;
    case LV_EVENT_RELEASED:
    case LV_EVENT_PRESS_LOST: lv_obj_remove_state(circle, LV_STATE_PRESSED); break;
    default: break;
  }
}

Slot* find(uint8_t id) {
  for (int i = 0; i < s_n; i++) if (s_slot[i].id == id) return &s_slot[i];
  return nullptr;
}

}  // namespace

void build(lv_obj_t* screen, const ActionDef* defs, int n, lv_event_cb_t onPress) {
  if (n > MAX_ACTIONS) {
    printf("[actionbar] too many actions (%d), showing %d\n", n, MAX_ACTIONS);
    n = MAX_ACTIONS;
  }
  s_n = n;
  const int hitH = SCREEN_H - TOP;
  for (int i = 0; i < n; i++) {
    const ActionDef& d = defs[i];
    const int x0 = i * SCREEN_W / n, x1 = (i + 1) * SCREEN_W / n;   // exact tiling: no overlap, no gap
    const int w = x1 - x0;

    lv_obj_t* hit = lv_obj_create(screen);
    lv_obj_remove_style_all(hit);   // drops local pos/size too (LVGL 9 stores them as styles): set after
    lv_obj_set_pos(hit, x0, TOP);
    lv_obj_set_size(hit, w, hitH);
    lv_obj_set_scrollable(hit, false);
    lv_obj_set_flag(hit, LV_OBJ_FLAG_CLICKABLE, true);

    lv_obj_t* c = lv_obj_create(hit);
    lv_obj_remove_style_all(c);
    lv_obj_add_style(c, &theme::btnCircle, 0);
    lv_obj_add_style(c, &theme::btnPressed, LV_STATE_PRESSED);
    lv_obj_add_style(c, &theme::btnLatched, LV_STATE_CHECKED);
    lv_obj_set_size(c, CIRCLE, CIRCLE);
    lv_obj_set_pos(c, (w - CIRCLE) / 2, CIRCLE_CY - CIRCLE / 2 - TOP);
    lv_obj_set_flag(c, LV_OBJ_FLAG_CLICKABLE, false);
    lv_obj_set_scrollable(c, false);

    lv_obj_t* img = lv_image_create(c);
    lv_image_set_src(img, d.icon);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, -1);   // the 3 px rim sits below the icon's optical centre
    lv_obj_set_flag(img, LV_OBJ_FLAG_CLICKABLE, false);

    // The rest ring (need-pacing D5): a child of the hit container, NOT of the circle (the circle has
    // a child, so no layered styles on it; and the ring must not sink with the pressed circle).
    // Hidden until setRest(); no knob, not clickable (presses land on the hit container).
    lv_obj_t* arc = nullptr;
    if (d.rests) {
      arc = lv_arc_create(hit);
      lv_obj_remove_style_all(arc);   // drops the theme + local size/pos: set after
      lv_obj_set_size(arc, RING, RING);
      lv_obj_set_pos(arc, (w - RING) / 2, CIRCLE_CY - RING / 2 - TOP);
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
      // Seed the props setRest / tick change later, so those only overwrite (a new local prop reallocs).
      lv_obj_set_style_translate_x(c, 0, 0);
      lv_obj_set_style_image_recolor(img, theme::col(theme::REST_GREY_ICON), 0);
      lv_obj_set_style_image_recolor_opa(img, LV_OPA_TRANSP, 0);
    }

    lv_obj_add_event_cb(hit, forwardPress, LV_EVENT_ALL, c);
    lv_obj_add_event_cb(hit, onPress, LV_EVENT_PRESSED, (void*)(intptr_t)d.id);

    s_slot[i] = {d.id, {(int16_t)x0, (int16_t)TOP, (int16_t)w, (int16_t)hitH}, c, img, d.bgHex, arc, REST_STEPS,
                 false, 0, 0};
    paintCircle(s_slot[i], false);
  }
}

void setIcon(uint8_t id, const lv_image_dsc_t* icon) {
  Slot* s = find(id);
  if (s && icon) lv_image_set_src(s->img, icon);   // a local image recolour (resting) stays on the image
}

void setLatched(uint8_t id, bool latched) {
  Slot* s = find(id);
  if (!s) return;
  if (latched) lv_obj_add_state(s->circle, LV_STATE_CHECKED);
  else lv_obj_remove_state(s->circle, LV_STATE_CHECKED);
}

void setVisible(bool visible) {
  for (int i = 0; i < s_n; i++) {
    lv_obj_t* hit = lv_obj_get_parent(s_slot[i].circle);
    if (visible) lv_obj_remove_flag(hit, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(hit, LV_OBJ_FLAG_HIDDEN);
  }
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
  const bool wasResting = s->restStep < REST_STEPS, resting = step < REST_STEPS;
  s->restStep = step;
  if (resting) lv_arc_set_angles(s->arc, 0, step * (360 / REST_STEPS));
  if (resting == wasResting) return;
  paintCircle(*s, resting);
  lv_obj_set_style_image_recolor_opa(s->img, resting ? ICON_GREY : LV_OPA_TRANSP, 0);   // greyed icon (no children: no layer)
  lv_obj_set_hidden(s->arc, !resting);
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
  return s ? s->hit : Rect{0, 0, 0, 0};
}

int count() { return s_n; }

}  // namespace actionbar
