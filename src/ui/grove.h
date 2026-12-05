#pragma once
#include <stdint.h>
#include <lvgl.h>
#include "../core/grove.h"
#include "rect.h"

// The grove's unlocks on the Grove tile (grove-and-rooms D9): a treehouse with its own trunk, a swing,
// a pond and up to 8 flowers, drawn as shapes in every biome. Four custom-draw objects, created once
// in ui::buildScene and only moved, shown and invalidated afterwards:
//   treehouse, pond, swing - right after the trees layer, before the decor, clouds, critters, poop and
//                            grass (so the grass sways in front of the swing's legs and a poop is never
//                            covered);
//   flowers                - right after the grass, behind the pet and the foreground effects.
// Positions come from the active biome's Biome::grove (null = GROVE_DEFAULT in grove.cpp), relative to
// its horizon. The pond is filled with the live SKY_COLOR, so it follows the sky through the day and
// night (setSkyPhase repaints the scene). Nothing moves at rest: an object is redrawn only when the
// count, the biome or the sky changes, or for a short reaction (react).
namespace grove_view {

void buildBack(lv_obj_t* tile);    // treehouse, pond, swing (ui::buildScene, right after the trees)
void buildFront(lv_obj_t* tile);   // the flowers (ui::buildScene, right after the grass)
void layout();                     // place for the active biome + horizon (ui::onSpeciesChanged); also at build

// What the active animal's good-care days unlock (grove::level, grove::flowers). Safe before build (kept
// and applied there). Invalidates and logs "[grove] unlocks lvl=L flowers=F" only when it changes.
void set(uint16_t goodDays);
void setScenery(bool on);          // game mode hides them with the trees and grass (ui::setScenery)

bool shown(grove::Unlock u);       // drawn now (unlocked, and the scenery is on)
// The unlock's screen box (for story 8's taps and visits and the reveal's burst); {0,0,0,0} when not shown.
// UNLOCK_FLOWERS = the box around every shown flower.
Rect rect(grove::Unlock u);
Rect flowerRect(int i);            // the i-th flower (0-based, in the order they appear); {0,0,0,0} when not shown
void ballSpot(int& x, int& y);     // the kick ball's rest centre in the grass (story 8, D11)

// A short reaction (story 8's taps; the reveal): the swing sways, the pond ripples, the treehouse's window
// lights up, a flower wiggles (`flower` = its index; -1 = the newest). Changes nothing else. Loop clock.
void react(grove::Unlock u, uint32_t now, int flower = -1);
void tick(uint32_t now);           // advance a reaction: invalidates only when its drawn step changes

}  // namespace grove_view
