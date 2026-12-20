#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "../core/today.h"
#include "../core/critter.h"

// The day's visitor in the Grove (fresh-days-and-wardrobe D7; daily-surprises "The visitor"): one lv_image in the
// Grove tile's critter layer (behind the pet, in front of the treehouse, pond and swing, behind the grass, the
// flowers, the ball and a poop), created once by ui::buildScene and only shown, hidden, moved and given another
// picture after that. Its picture is the kind's icon (about 32 px, img/ui/visitor_*.png), its paths come from
// core/critter (whole pixels, 100 ms steps). It moves only while ui::animateScenery runs (the Grove shown), with
// the scenery on (a game hides it).
//
// main owns the gate (a visitor day, home, awake, not the night window) and the meeting: want() every pass, a tap
// through grove_view's tap handler (TAP_VISITOR, hit-tested before the unlocks), tap() for the move (at every tap:
// it stays all day), bye() at the night window (its move as a goodbye, then it leaves by the nearest edge).
//
// The moment with the pet (visitors-stay-and-play D3, D4): a second lv_image, the front twin, built once at boot on
// the overlay in front of the pet (main's setup, next to the foreground effects), hidden, same pictures. main starts
// the moment at the tap (startMoment, on the pet's grove visit's clock) and ends it in visitEnded (endMoment, done or
// cut short). For the moment and the rejoin after it the twin shows and the critter-layer image hides; at the
// hand-off back to its wander (the visitor in its lane again, clear of the pet) they swap back. Only one of the two is
// ever shown. Leaving the Grove, a game, a hide or another kind swap back at once (the twin is on the overlay, which
// every room shows).
namespace visitor_view {

void build(lv_obj_t* tile);                      // ui::buildScene, right after the wandering butterfly
void buildFront(lv_obj_t* overlay);              // main's setup: the front twin, after the foreground, before the effects

// The kind's picture (frame 0 or 1), or null: a visitor without one is never picked (main's icon mask).
const lv_image_dsc_t* icon(today::Scene kind, int frame);
bool hasIcon(today::Scene kind);

// main's gate, every pass: the visitor to show now (None = none). A different kind starts it wandering; None
// hides it, except while it says goodbye or leaves (it finishes first, and whatever is wanted next waits).
void want(today::Scene kind);
// The tap: its move starts, or starts again from where the last one began; when the move ends it wanders on from
// where it stood (false when it is not shown, or saying goodbye or leaving).
bool tap(uint32_t now);
// The goodbye (main, when the night window starts or the day ends while it is shown): its move, then it leaves by
// the nearest edge, hidden once off screen. False when it is not shown (nothing to say goodbye to).
bool bye(uint32_t now);
bool leaving();                                  // saying goodbye (or about to, once its rejoin is over) or leaving

// The moment (D3, D4): `kind` must be the one shown, wandering, moving or rejoining. It swaps to the twin and runs
// critter::meet from where it is now toward the pet `a` (the pet's box and head after the visit's reach), `now` = the
// pet's visit start. False (nothing changes) when it can't: not shown, another kind, saying goodbye, no twin.
bool startMoment(today::Scene kind, const critter::Anchor& a, uint32_t now);
// The moment rejoins its wander path by itself when the pet's back hops start (critter::MEET_BACK_MS, D3); endMoment
// is the cut short (or the visit's end, by then a no-op): it rejoins from where it is (critter::rejoin, ~600 ms, still
// on the twin), then swaps back. Safe at any time; false when it was not meeting the pet any more.
bool endMoment();
bool inMoment();                                 // between startMoment and its rejoin
// ui::roomChanged: the Grove shown or not. Leaving it hides the twin at once (a moment or a rejoin skips to its
// wander, on the critter layer, which slides away with the Grove tile).
void groveShown(bool on);

void tick(uint32_t now);                         // ui::animateScenery: place it on its 100 ms step, show / hide
void setScenery(bool on);                        // ui::setScenery: a game hides it

// A press at (x, y) lands on the shown visitor (its box and an 8 px margin), not leaving: grove_view's press
// handler gives it the press before the flowers and the ball in front of it.
bool hits(int x, int y);
// Its middle on screen (where the pet looks and the debug tap presses); false when not shown.
bool centre(int& x, int& y);

}  // namespace visitor_view
