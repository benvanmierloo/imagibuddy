#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "ui/rect.h"

// The Grove's four care stars (grove-and-rooms D10), in the action bar's reserved strip of the Grove
// page: tummy (bowl), fun (ball), clean (soap), bedtime (moon), left to right. Each is a 56 x 44 px
// target with a drawn star and its need's 14 px picture: gold with the picture in full colour when
// earned today, cream with a grey outline and a faded picture otherwise. The third carries a small
// flower mark in its corner (three stars grow a flower). Hardware-free (LVGL only): the desktop
// simulator builds this file too.
//
// Heap rules: ONE custom-draw object, built once; the four targets are a manual hit test on x (no
// child objects). It is invalidated only when the stars change and for the short sparkle; the draw
// callback culls each slot against the clip area. actionbar shows / hides it with the Grove page.
namespace stars {

constexpr int COUNT = 4;
constexpr int SLOT_W = 56, SLOT_H = 44;
constexpr int W = COUNT * SLOT_W;

typedef void (*TapFn)(int slot);   // 0 tummy, 1 fun, 2 clean, 3 bedtime (the slot's star bit is 1 << slot)

// Build on `screen` at (x, y), hidden until shown (actionbar::setWidget does that). onTap fires on the
// press edge (LV_EVENT_PRESSED) with the slot under the finger.
lv_obj_t* build(lv_obj_t* screen, int x, int y, TapFn onTap);
// Today's earned stars as bits (1 << slot; core/grove.h STAR_*). Invalidates only on a change.
void set(uint8_t mask);
uint8_t shown();
// The slot twinkles for ~0.9 s (a star just earned while the Grove is shown). Driven by tick().
void sparkle(int slot, uint32_t now);
void tick(uint32_t now);
Rect slotRect(int slot);           // screen box of a target (debug taps)

}  // namespace stars
