#pragma once
#include <lvgl.h>

// The four indoor backdrops (grove-and-rooms D4): Bedroom, Bathroom, Kitchen and Games corner, each
// ONE full-tile custom-draw object made of rects, circles and ovals (no picture files). A backdrop
// draws, back to front: the wall and floor in the candy palette (day, or the same colours mixed toward
// the night navy), a window with the live SKY_COLOR and a sun or moon by phase, and the room's
// furniture. It reads SKY_COLOR and the theme's night flag at draw time, so ui::setSkyPhase's scene
// repaint is all a phase change needs.
//
// Draw rules (docs/architecture.md section 6): every piece is culled against the clip area, there is no
// opacity or transform, and nothing is allocated after build(). Furniture stays off the top bar, the
// action bar, the two arrow tabs and the four poop boxes; the pet's box holds only low pieces drawn
// behind it (the bed's headboard, the tub, the rugs). interiors.cpp checks this with static_asserts.
namespace interiors {

// One backdrop on `tile` (full size, at 0,0), for `room` (rooms::Room, never the Grove). The caller
// sends it to the back of the tile so the tile's poop objects draw above it.
lv_obj_t* build(lv_obj_t* tile, int room);

}  // namespace interiors
