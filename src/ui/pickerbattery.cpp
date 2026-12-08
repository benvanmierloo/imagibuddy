#include "ui/pickerbattery.h"

#include "render/draw.h"
#include "ui/theme.h"

namespace pickerbattery {

// Geometry inside the 32x34 box, centred on the row's button height (34): a 26x14 outline (2 px border), a
// 3x6 tip against its right edge, and a fill bar in the outline's 22x10 inside with a 1 px gap, so the bar is
// 20x8 at most and each of the four steps is 5 px. All drawn with bg + border only: no opacity (invariant 12).
static const int OUT_X = 1, OUT_Y = 10, OUT_W = 26, OUT_H = 14, BORDER = 2;
static const int TIP_X = OUT_X + OUT_W, TIP_Y = 14, TIP_W = 3, TIP_H = 6;
static const int FILL_X = OUT_X + BORDER + 1, FILL_Y = OUT_Y + BORDER + 1, FILL_H = OUT_H - 2 * (BORDER + 1);
static const int STEP_W = 5;   // 4 steps x 5 = the bar's 20 px

// The fill is the box's third child (set() finds it by index: no pointer to go stale when the picker goes).
static const uint32_t FILL_CHILD = 2;

lv_obj_t* add(lv_obj_t* row) {
  lv_obj_t* box = draw::obj(row, 0, 0, W, H);

  lv_obj_t* out = draw::obj(box, OUT_X, OUT_Y, OUT_W, OUT_H);
  lv_obj_set_style_border_width(out, BORDER, 0);
  lv_obj_set_style_border_color(out, theme::col(theme::INK), 0);
  lv_obj_set_style_border_opa(out, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(out, 3, 0);

  lv_obj_t* tip = draw::obj(box, TIP_X, TIP_Y, TIP_W, TIP_H);
  lv_obj_set_style_bg_color(tip, theme::col(theme::INK), 0);
  lv_obj_set_style_bg_opa(tip, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(tip, 1, 0);

  lv_obj_t* fill = draw::obj(box, FILL_X, FILL_Y, STEP_W, FILL_H);   // child 2 (FILL_CHILD)
  lv_obj_set_style_bg_opa(fill, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(fill, 1, 0);

  draw::show(box, false);
  return box;
}

void set(lv_obj_t* box, battery::Tone tone, int steps) {
  if (!box) return;
  if (tone == battery::Tone::None) { draw::show(box, false); return; }
  lv_obj_t* fill = lv_obj_get_child(box, FILL_CHILD);
  if (!fill) return;
  if (steps > battery::ICON_STEPS) steps = battery::ICON_STEPS;
  const uint32_t hex = tone == battery::Tone::Green ? theme::BATT_OK
                     : tone == battery::Tone::Orange ? theme::BATT_MID
                                                     : theme::BATT_LOW;
  lv_obj_set_style_bg_color(fill, theme::col(hex), 0);
  if (steps > 0) lv_obj_set_width(fill, steps * STEP_W);
  draw::show(fill, steps > 0);
  draw::show(box, true);
}

}  // namespace pickerbattery
