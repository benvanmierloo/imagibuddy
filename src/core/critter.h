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
// critters to the left, the butterfly to the right.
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

}  // namespace critter
