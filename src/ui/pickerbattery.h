#pragma once
#include <lvgl.h>
#include "core/battery.h"   // battery::Tone (the rule lives there: iconSteps / iconTone)

// The picker's battery icon (battery-awareness D4): three plain lv_objs in a 32x34 box at the end of the
// picker's bottom row, after the gear. It is the look only; the rule (steps, colour) is battery::iconSteps /
// iconTone, and main.cpp's pickerBattery() feeds it from the one Monitor. Shared by the firmware's picker
// (main.cpp buildPicker) and the simulator's copy of it (--picker-battery), so the placement is checked once.
// LVGL only. Nothing here is clickable or scrollable: a tap on the icon is a tap on the picker's panel.
namespace pickerbattery {

constexpr int W = 32, H = 34;   // the box: the row's button height, so the flex row stays aligned

// Build the box under `row` and return it. The caller keeps it only as long as the picker lives: it is
// deleted with the picker, so the closed pet holds none of it. Start it hidden (Tone::None) until set().
lv_obj_t* add(lv_obj_t* row);

// Show `steps` (0..battery::ICON_STEPS) filled in `tone`. Tone::None hides the whole box (no cell known).
// 0 steps shows the empty outline.
void set(lv_obj_t* box, battery::Tone tone, int steps);

}  // namespace pickerbattery
