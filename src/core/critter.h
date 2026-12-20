#pragma once
#include <stdint.h>
#include "today.h"

// The day's visitor's paths in the Grove (fresh-days-and-wardrobe D7; daily-surprises "The visitor"). Pure
// numbers, no LVGL (native-tested: test/test_critter): where the critter's box is at a time, in whole pixels,
// on 100 ms steps (~10 fps, architecture §6 invariant 11), and which of its two frames shows. ui/visitor owns
// the lv_image and calls these; main owns the gate and the meeting.
//
// Where it goes (screen coordinates, the shared layout's numbers for horizon 165):
//   the ground lane (ladybug, snail, bird, hedgehog, frog): x 2..62, left of the treehouse's trunk (x 65-74,
//     down to the horizon; the visitor lies in front of its press area), the resting ball (x 63-83) and the pet's box (x 85-234), its
//     feet on the grass at hz + 16 (y 181), just above the left flowers (y 182-194), below the hut and the left arrow
//     tab (y 86-141). A poop (x 35-60, y 147-192) draws in front of it; grove_view still gives the visitor a
//     press in its box that a flower or the ball took.
//   the air (butterfly): x 236..318 right of the pet's box, y 40..85, below the meters' touch strip (y < 34),
//     above the swing's beam (y 96) and the right arrow tab (y 86).
// It stays all day; at the night window it does its move as a goodbye and leaves by the nearest edge: the ground
// critters to the left, the butterfly to the right. A tap with the pet free plays a moment together (meet, then
// rejoin; visitors-stay-and-play D3), drawn in front of the pet.
namespace critter {

static constexpr uint32_t STEP_MS  = 100;    // one whole-pixel step per 100 ms (~10 fps)
static constexpr uint32_t MOVE_MS  = 1200;   // the tap's move, and the goodbye's

// The keep-outs the paths stay clear of (inclusive boxes), for the test and the comments above.
static constexpr int PET_X0 = 85, PET_X1 = 234;
static constexpr int TOP_Y1 = 33;            // the meters' touch strip (y 0-33)
static constexpr int BAR_Y0 = 196;           // the action bar
static constexpr int TAB_Y0 = 86, TAB_Y1 = 141, TAB_L_X1 = 31, TAB_R_X0 = 288;

// The wet day's puddle / snow pile (D7; ui/grove draws it): its spot when a biome's GroveLayout leaves puddleX at
// 0, right of the pet's box and just below the swing's feet, above the right-hand flowers: the centre at x 259,
// hz + 10, its box x 240-278, y hz + 6 .. hz + 15. Clear of every keep-out below, the visitor's lanes, the pond,
// the ball and the flowers (test_critter); only the fourth poop's box (x 251-276, y 171-192) overlaps it, and a
// poop draws in front.
static constexpr int PUDDLE_X = 259, PUDDLE_DY = 10;
static constexpr int PUDDLE_HALF_W = 19, PUDDLE_UP = 4, PUDDLE_DOWN = 5;   // its box around the centre (inclusive)

struct Pose {
  int16_t x, y;      // the box's top left, screen pixels
  uint8_t frame;     // 0 or 1: facing left / right (the side-view critters), wings open / up (the butterfly)
};
struct Size { uint8_t w, h; };

// The icon's size (tools/ui_icons.py's rows; {0,0} for a non-visitor).
Size sizeOf(today::Scene kind);
// The box a kind's wander and move stay in (x0, y0, x1, y1 inclusive) for this horizon.
void bounds(today::Scene kind, int horizonY, int& x0, int& y0, int& x1, int& y1);

// Wandering, on the absolute loop clock (so a pause away from the Grove leaves nothing to catch up): the
// butterfly flutters on a sine wave in the air, the ladybug and the snail crawl slowly to and fro, the bird
// hops, the hedgehog trots and stops, the frog leaps. Quantised to STEP_MS.
Pose wander(today::Scene kind, uint32_t t, int horizonY);
// The tap's move, `dt` ms after the tap (0..MOVE_MS; then it sits at `from`): the butterfly loops, the
// ladybug, bird and hedgehog hop, the snail peeks up, the frog leaps straight up. Stays inside bounds().
Pose move(today::Scene kind, uint32_t dt, Pose from, int horizonY);
// Leaving (after the goodbye's move), `dt` ms after it set off from `from`: off the nearest edge. `gone` once the box
// is off screen.
Pose leave(today::Scene kind, uint32_t dt, Pose from, bool& gone);

// ---- the moment with the pet (visitors-stay-and-play D3; daily-surprises "Playing with the visitor")
// The visitor's half of a grove visit: in step with the pet's table (play::visitPose: the shared go hops to 750 ms,
// the play window 750..2250, the back hops from 2250 to play_tune::VISIT_MS). ui/visitor draws it on its front twin
// (D4), so a meet pose may cover the pet, the flowers and the ball, but never leaves the screen or reaches the action
// bar, the meters' strip (TOP_Y1) or the arrow tabs (TAB_*: they are built after the twin and would draw over it).
static constexpr uint32_t MEET_AT_MS   = 750;    // at its spot (the pet's arrive key)
static constexpr uint32_t MEET_BACK_MS = 2250;   // its part is over: it holds here until rejoin (the pet's back hops)
static constexpr uint32_t REJOIN_MS    = 600;    // from where the moment left it back onto its wander path

// Where the pet is for the moment. main fills it at the tap from the live pet, with the visit's reach already added
// (the pet is still home when the tap lands, and the visitor heads for where it will be): the pet's drawn box
// (stagePetBox), its head (petHeadAnchor) and its body part's box (petBodyBox). Pure numbers, no species literals
// (architecture §6, rule 2): every spot is worked out from these in meet().
struct Anchor {
  int16_t petX0, petX1;   // the pet's box after the reach, inclusive x (stagePetBox x + reach .. x + w - 1 + reach)
  int16_t petY0;          // its top (only for a missing head)
  int16_t headX, headY;   // the head's top centre after the reach (petHeadAnchor x + reach, y)
  int16_t headHalfW;      // half the head's drawn width (petHeadAnchor)
  bool    head;           // petHeadAnchor answered; false = a head guessed from the box (its top centre, a quarter wide)
  // The body part's drawn box after the reach (petBodyBox, x + reach; inclusive). Much narrower than the pet's box on
  // a thin animal (a flamingo's or a giraffe's box has room for the ears, the tail and the wider animals), and its legs
  // and a long neck are in it. The ground spots, the ladybug's climb and its side perch come from it.
  int16_t bodyX0, bodyY0, bodyX1, bodyY1;
  bool    body;           // petBodyBox answered; false = the box's sides, from a guessed head's bottom to the grass
};

// Its spot at MEET_AT_MS: the ground critters on the grass, tucked a few px into the body's near edge (the side
// `from` is on), by the pet's feet; the butterfly just above the head's near side. Clamped like every meet pose (fit:
// on screen, below the meters' strip, above the action bar, clear of the arrow tabs).
Pose meetSpot(today::Scene kind, Pose from, const Anchor& a, int horizonY);
// The moment, `dt` ms after the tap, from `from` (its pose at the tap). 0..MEET_AT_MS: to meetSpot (the ground
// critters walk or hop, the butterfly flies); MEET_AT_MS..MEET_BACK_MS: its part; then it holds the MEET_BACK_MS
// pose. Parts: the butterfly flies an arc over the head and a little loop, then settles by the far ear (on a head
// too small to sit on without hiding it, beside the head's top corner); the ladybug walks along the grass in front of
// the pet's near leg, climbs up the body's near side and sits there (on a big head it climbs on, onto the cheek at the
// head's near edge), and giggles; the snail creeps a few px further ahead of the pet (it wins the race); the bird
// hops three times in step with the pet (on the ground at 750, 1250, 1750, 2250, at the top at 1000, 1500, 2000);
// the hedgehog curls up (frame swaps and a 3 px squat, never scaled) and pops out at 1500; the frog leaps over the
// head to the far side by 1500 and back by 2250 (as high as the meters' strip lets it: below a tall head's top it
// passes in front of the head). A pure function of `dt` on `step` steps (STEP_MS; 3.2 may pass 50 for the frog, design
// Risks), and a step that holds a beat (750 and 2250; the bird's 1250 and 1750 too) shows that beat: so at 100 ms
// the spot shows from the 700 step and the hold from the 2200 step.
Pose meet(today::Scene kind, uint32_t dt, Pose from, const Anchor& a, int horizonY, uint32_t step = STEP_MS);
// Back to wandering, `dt` ms after it set off from `from` (where the moment left it, the hold or a cut-short pose):
// straight toward wander(kind, t) (the fliers and hoppers with a little arc; kept clear of the arrow tabs like a meet
// pose), and exactly wander(kind, t), its frame too, from REJOIN_MS on. Pass the live wander clock as `t` on every call
// (ui/visitor: now - its lag), so it chases its path and the hand-back to wander() has no jump. Whole pixels on `step` steps.
Pose rejoin(today::Scene kind, uint32_t dt, Pose from, uint32_t t, int horizonY, uint32_t step = STEP_MS);

}  // namespace critter
