#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "ui/rect.h"

// The Grove's star bar (grove-steady-care D6), in the action bar's reserved strip of the Grove page:
// six plain stars in a row, one for each care star earned today. As many as were earned (up to six) are
// gold with a darker rim, from the left; the rest are cream with a grey outline. The sixth carries a
// small flower mark in its corner (six stars grow a flower, and make a good-care day). No pictures and
// no text. The whole strip is ONE tap target (the room the pet needs most is the caller's choice).
// Hardware-free (LVGL only): the desktop simulator builds this file too.
//
// Heap rules: ONE custom-draw object, built once; there are no child objects. It is invalidated only
// when the count changes and for the short sparkle; the draw callback culls each slot against the clip
// area. actionbar shows / hides it with the Grove page.
namespace stars {

constexpr int COUNT = 6;                   // stars in the bar; a count above this keeps the bar full
constexpr int SLOT_W = 37, SLOT_H = 44;    // one star's slot; six of them centred in W (1 px spare each side)
constexpr int W = 224;                     // the strip's width (the action bar's reservation)

typedef void (*TapFn)();                   // the strip was pressed anywhere

// Build on `screen` at (x, y), hidden until shown (actionbar::setWidget does that). onTap fires on the
// press edge (LV_EVENT_PRESSED).
lv_obj_t* build(lv_obj_t* screen, int x, int y, TapFn onTap);
// Today's star count. The first min(count, COUNT) stars are gold. Invalidates only the slots that change.
void set(uint8_t count);
uint8_t shown();                           // the gold stars shown now (the count, capped at COUNT)
// The newest gold star twinkles for ~0.9 s (a star just earned while the Grove is shown): slot
// shown() - 1, which is slot 5 once the bar is full. Call it after set(). Driven by tick().
void sparkle(uint32_t now);
void tick(uint32_t now);
Rect rect();                               // screen box of the whole strip (the debug tap)

}  // namespace stars
