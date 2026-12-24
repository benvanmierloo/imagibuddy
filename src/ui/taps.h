#pragma once
#include <lvgl.h>
#include "core/tap.h"

// Buttons that act when the finger lifts (safer-choices D1). Every screen on top of the pet's home screen uses
// these; the home screen and the games themselves act on LV_EVENT_PRESSED. LVGL's own CLICKED is not enough: it
// also fires when the finger slid off the button first. The rule is core/tap's ReleaseJudge. While the finger is
// off the button it loses LV_STATE_PRESSED, so it stops looking pressed. LVGL only (the simulator builds it too).
namespace taps {

// Call `cb` for a counted tap on `obj` (made clickable by the caller), with `userData` in the event.
void onTap(lv_obj_t* obj, lv_event_cb_t cb, void* userData = nullptr);

// The button's screen box, and the finger's position in an input event: for a control with its own judge.
tap::Box boxOf(lv_obj_t* obj);
bool point(lv_point_t& p);

// The round pink back arrow, 44 x 44 px (the egg screen, the renaming keyboard). Fredoka has no arrow: it is drawn.
constexpr int BACK_SZ = 44;
lv_obj_t* backArrow(lv_obj_t* parent, int x, int y, lv_event_cb_t cb);

}  // namespace taps
