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

// Taps (story 8, D11): the treehouse (its hut, platform and canopy, or the trunk), the pond (8 px around
// it), the swing (its box), each flower (8 px around it) and the resting ball take a press
// (LV_EVENT_PRESSED); everywhere else on the tile a press falls through as before. Each object hit-tests its
// drawn shape (LV_OBJ_FLAG_ADV_HITTEST) rather than its box: the flowers' object spans the front strip.
constexpr int TAP_BALL = grove::UNLOCK_COUNT;
// The day's visitor (fresh-days-and-wardrobe D7, ui/visitor): hit-tested before the unlocks. Its image lies in
// front of the treehouse, pond and swing; a press that the flowers or the ball (in front of it) would take is
// given to the visitor when it lands in the visitor's box (visitor_view::hits).
constexpr int TAP_VISITOR = grove::UNLOCK_COUNT + 1;
// The wet day's puddle / snow pile (D7): next after the visitor (a press in its box that the flowers took is its).
constexpr int TAP_PUDDLE = grove::UNLOCK_COUNT + 2;
typedef void (*TapFn)(int what, int flower);   // what: a grove::Unlock, TAP_BALL, TAP_VISITOR or TAP_PUDDLE; flower: its index (flowers only)
void onTap(TapFn fn);
void tapTarget(lv_obj_t* o, int what, int pad);   // another Grove object reports its presses as `what` (the visitor)

// The kick ball resting in the grass (D11): the active animal's own kick-ball prop (CAP_KICK with a ball;
// null for the others = no ball), straight from flash, scaled down to ~20 px (LV_IMAGE_ALIGN_CONTAIN on a
// 20 x 20 childless image) at ballSpot, in front of the grass and the flowers, behind the pet. Its press area
// is 44 x 44. `want` is main's gate (home, no egg, no kick running); it also hides with the scenery (games).
void buildBall(lv_obj_t* tile);    // ui::buildScene, after buildFront
void showBall(bool want);          // every loop pass; touches LVGL only on a change
bool ballShown();

// A point a finger would press on `what` (the n-th flower for flowers; the visitor's or puddle's middle): the debug
// taps. False when not shown.
bool tapPoint(int what, int flower, int& x, int& y);

// The wet day's puddle or snow pile (fresh-days-and-wardrobe D7; daily-surprises "Weather"): one custom-draw object
// (culled, procedural: a blue ellipse with a highlight, or a white mound with a blue-grey rim so it reads on the
// winter drifts) in the critter layer (behind the visitor, the poop, the grass, the flowers and the pet), created
// once and only shown, hidden and invalidated. At the layout's puddleX / puddleDy (0 = core/critter's default
// spot). It hides with the scenery (games). A press on it is TAP_PUDDLE (6 px around its box).
enum class Wet : uint8_t { None, Puddle, Pile };
void buildPuddle(lv_obj_t* tile);  // ui::buildScene, right before visitor_view::build
void setWet(Wet w);                // main's weather gate (the sim's --weather); change-only, logs "[grove] puddle ..."
Wet wet();
Rect puddleRect();                 // its box; {0,0,0,0} when not shown
// The tap's reaction: the puddle ripples (three rings, 1.5 s), the pile puffs (its top bobs, 0.9 s). grove_view::tick
// advances it, invalidating only when its drawn step changes.
void reactPuddle(uint32_t now);

}  // namespace grove_view
