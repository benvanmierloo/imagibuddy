#pragma once
#include <stdint.h>
#include <lvgl.h>

// The five rooms (grove-and-rooms D1, D2, D4c): one tile each in ui::tileview(), in this order,
// with the Grove (home) in the middle. The ends don't wrap. Rooms change only through go():
// the arrow tabs call it, and later the shortcuts and the automatic moves.
//
// Heap rules: the backdrops, the two tabs and the dots are created once in build(); a room
// change only scrolls the tileview and shows / hides / restyles them. No allocation.
//
// The Grove tile is the animal's scene (ui.cpp). Each indoor tile is a procedural backdrop
// (ui/interiors) with its own poop objects above it; the scenery and the season's drift run only
// while the Grove is shown (ui::roomChanged, called from main's onRoomChange).
namespace rooms {

enum Room : uint8_t { BEDROOM, BATHROOM, GROVE, KITCHEN, GAMES, COUNT };

// The arrow tabs (D2): 32 x 56 px pills at the screen edges, y 86-142. The indoor furniture keeps clear of them.
constexpr int TAB_W = 32, TAB_H = 56, TAB_Y = 86;

typedef void (*ChangeFn)(int from, int to);

// After ui::buildScene and every other overlay object (the tabs and dots sit on top of the
// overlay). Builds the indoor backdrops on their tiles (at the back, under the tile's poop) and the
// tabs + dots on the overlay.
void build(lv_obj_t* overlay);
void onChange(ChangeFn fn);         // called after every room change (main.cpp's hook for later stories)

// Show room i (clamped to 0..COUNT-1, no wrap). anim = slide if the measured slide allows it
// (see rooms.cpp), else instant. Updates the tabs and dots. The room name is shown only for
// a tab tap (go is also called by code, which shows no name).
void go(int i, bool anim);
int current();

// A move by the child's own choice (a tab tap, a shortcut; D4c, D7): go(i) and the room's name in the badge
// for ~1.2 s. Does nothing and returns false when room i is already shown (or out of range). The caller
// checks that navigation is allowed (main.cpp navAllowed()); a tab checks it through setNavVisible.
bool goByChoice(int i);

// Navigation rests (D2): while off, the tabs AND the dots are hidden (the dots would overlap the
// bath bar) and a tab press does nothing. go() still works: the automatic moves (D8) use it.
// main.cpp pushes navAllowed() here, only when it changes.
void setNavVisible(bool on);

#ifdef DEBUG_KEYS
// Story-1 measurement (grove-and-rooms 1.3): the next animated go() logs each frame's render
// time and the total slide time over serial. The tap-through probe: a small clickable object
// on the Grove tile (outside the pet), shown on demand; returns its centre.
lv_obj_t* debugProbe(bool show, int& cx, int& cy);
void debugTabCentre(bool right, int& cx, int& cy);   // where a tab sits (for a synthetic tap)
#endif

}  // namespace rooms
