#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "core/life.h"
#include "render/draw.h"

// The worn piece (openspec hatch-and-grow D9, fresh-days-and-wardrobe D2): ONE custom-draw object above
// the pet, drawn procedurally (no art: a handful of culled primitives per piece, zero flash) at the rig's
// live head anchor, scaled by the head's half-width so it follows breathing, lean and the stage's head
// proportions. Created once at boot; afterwards only moved / resized / shown / hidden (no lv_anim: the
// pop-on runs from the loop clock). Hardware-free (LVGL only): the desktop simulator builds this file too.
namespace gift {

typedef bool (*HeadAnchorFn)(int& x, int& y, int& halfW);

// After the pet (the object draws in front of it), before the particles.
void build(lv_obj_t* parent);
void setHeadAnchor(HeadAnchorFn fn);

// Wear this piece (None = nothing). `pop` plays the 350 ms pop-on from `now`.
void wear(life::Piece piece, uint32_t now, bool pop);
life::Piece worn();

// Once per loop after the rig's tick (it moved the head): reposition; hidden while the
// pet is not on screen (no anchor) or nothing is worn.
void tick(uint32_t now);

// The piece's shapes for a head whose top-centre anchor (the ear tops) is (ax, ay) and whose half-width is
// hw px, in screen coordinates; every primitive is culled. The wardrobe's tiles draw with this too.
void drawPiece(DrawCtx& dc, life::Piece piece, int ax, int ay, int hw);
// The pixels drawPiece can touch, as offsets from (ax, ay) for that hw (inclusive, a little margin).
void pieceBox(life::Piece piece, int hw, int& x0, int& y0, int& x1, int& y1);

}  // namespace gift
