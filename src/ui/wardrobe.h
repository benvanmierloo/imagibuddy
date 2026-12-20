#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "core/life.h"

// The wardrobe (openspec fresh-days-and-wardrobe D8): a panel in the lower part of the screen, on
// lv_layer_top(), that leaves the pet visible above it. Built on open and deleted on close (like the
// naming keypad and the picker), so it costs heap only while it is up. A full-screen transparent root
// absorbs every tap, so nothing behind it (the pet, the meters' room shortcuts, the bar) reacts.
//
// Tiles, two rows of four per page, a "next" arrow when there is more than one page, and a close button:
// "nothing", each owned piece drawn by gift::drawPiece at the tile's own anchor (a culled custom draw), then
// the locked tiles: each milestone piece not earned yet ("?" and "dag N"), the next idea piece with seven
// dots (filled = ideas toward it), and the other styles' accessories: for a grown-up each one not earned yet
// (the care button's picture and a bar of its count), before grown-up one tile with "?" and "dag 7". The worn
// tile has a pink ring. A tap on an owned tile or "nothing" calls the choose callback and moves the ring; a
// tap on a locked tile only wiggles it (whole pixels, loop clock).
// Hardware-free (LVGL only): the desktop simulator builds this file too. No lv_anim.
namespace wardrobe {

// One tile. Appending a kind only needs a value here, its place in tilesFor() and its look in the draw callback.
enum class TileKind : uint8_t {
  Nothing,      // take the worn piece off
  Piece,        // an owned piece: `piece`
  Milestone,    // a milestone piece still to come: `value` = the milestone (1..4), shows "?" and its day
  Idea,         // the next idea piece: `value` = the dots filled (0..6 of 7)
  Practice,     // a grown-up's other-style accessory not earned yet: `piece` = it, `value` = its care count (bar, soap/ball/book/treat)
  Grown,        // before grown-up, standing for all three: "?" and `value` = the day it starts (dag 7)
};
struct Tile {
  TileKind kind;
  life::Piece piece;   // Piece (and, for a locked tile, the piece it will be)
  uint8_t value;       // Milestone: m; Idea: dots filled; Practice: the care count; Grown: the day
};
constexpr int MAX_TILES = 32;          // 1 nothing + 16 pieces (owned or locked) + 1 idea or "dag 7", with room to spare
constexpr int PER_PAGE = 8;            // two rows of four
constexpr int IDEA_DOTS = life::IDEAS_PER_PIECE;

// The tiles for an animal, in order (no LVGL): "nothing", its owned pieces (Piece order), its milestone pieces
// still to come, the next idea piece while fewer than six are earned, then the other styles' accessories:
// `own` = a grown-up's settled style (one Practice tile per other style not earned yet, with its count), or
// Style::None before grown-up (one Grown tile). The caller passes `own` only for a hatched grown-up with a
// settled style, the gate `life::notePractice` counts under. Returns the count.
int tilesFor(uint8_t gifts, life::Style own, const life::WardrobeRec& w, Tile out[MAX_TILES]);

using ChooseCb = void (*)(life::Piece piece);   // an owned tile (its piece) or "nothing" (None) was tapped
using CloseCb = void (*)();                     // the close button: the caller closes (main leaves Mode::Wardrobe)

// Build the panel for this animal on page 0 (`gifts`, `own` and `w` as for tilesFor). `worn` is the piece on
// the pet now (its tile gets the ring). `dayFmt` is the locked tiles' day text, a printf format taking one
// unsigned long (tr(TextId::AgeFmt)). Ignored while already open.
void open(uint8_t gifts, life::Style own, const life::WardrobeRec& w, life::Piece worn, const char* dayFmt, ChooseCb choose, CloseCb close);
void close();                  // deleted asynchronously (safe from its own events)
bool isOpen();
void showPage(int page);       // (the next arrow cycles; the simulator shows a page directly)
int pages();
int tileCount();
// Once per loop pass while open: a locked tile's wiggle (loop clock). A no-op while closed.
void tick(uint32_t now);

}  // namespace wardrobe
