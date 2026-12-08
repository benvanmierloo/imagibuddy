#pragma once
#include <lvgl.h>
#include "core/herd.h"   // herd::Badge (the enum only: the simulator links no herd.cpp)

// The picker tile's badge (every-animal-alive D9): one 20 px icon in a tile's top-right corner showing what
// that animal needs. The rule is herd::badge(); this is only its look, shared by the firmware's picker
// (main.cpp pickerFill) and the simulator's copy of it (--picker-badges), so the placement is checked once.
// LVGL only.
namespace pickerbadge {

constexpr int SIZE = 20;   // the icons are 20 px (ui/icons.h)

// The icon for a badge: Food -> bowl, Drink -> drop, Play -> ball, Clean -> soap, Medicine -> medicine,
// Moon -> moon, House -> house. Null for None.
const lv_image_dsc_t* icon(herd::Badge b);

// Add the badge to `tile`'s top-right corner and return it. Returns null, creating nothing, for Badge::None
// (heap is tight: no hidden placeholder). Call it after the tile's face so the badge draws over it; the
// caller deletes it when the tile is refilled.
lv_obj_t* add(lv_obj_t* tile, herd::Badge b);

}  // namespace pickerbadge
