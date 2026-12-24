// Simulator "app": a flat scene stub (sky + ground) and the real pet rig on
// it, wired the way the firmware will be (pose-buffer-sized arena, feet on the
// species' geom box), or with useScene() the firmware's real scene (ui::buildScene + rooms).
// main.cpp owns the display, input and the CLI.
#pragma once
#include <stdint.h>
#include "rig/pet_rig.h"
#include "pet.h"   // Wish
#include "core/today.h"   // today::Idea
#include "core/forecast.h"   // forecast::Thought
#include "ui.h"          // ui::Cover
#include "ui/grove.h"    // grove_view::Wet
#include "core/life.h"   // Piece

namespace app {

// Scene + rig. `parts_in_ram` copies the RAM tier into a 72,000 B arena (like
// the board's pose buffer); false draws everything from the const data.
bool begin(bool parts_in_ram);

// The species to show (before begin()): its part set, geom box and biome
// colours. Only species with a generated src/art/<species>_parts.c are listed.
int speciesCount();
const char* speciesName(int i);
bool selectSpecies(const char* name);  // false if unknown
const char* species();
void nextSpecies();                    // interactive: swap to the next cut species
void tick(const RigInput& in);

// Emotions in src/pet.h order; each shows its rig expression (design D6).
int emotionCount();
const char* emotionName(int i);
int emotionByName(const char* name);   // -1 if unknown
void setEmotion(int i);
int emotion();

void setBaby(bool baby, uint32_t now_ms, bool instant);
void setBodyWidth(float w);                  // body width (weight), 1.0 = as cut; kept across setBaby / setStage
void setStage(int stage, life::Piece piece); // life stage 1..4 (baby kid teen grown) proportions + the worn piece (None = none)
bool baby();
void setAway(bool away);               // away = the pet is not drawn
bool away();
bool setAt(int y, int mo, int d, int h, int mi);   // --at: that moment's sky, sun or moon in Belgium (with --scene)
void setNight(bool night);             // scene stub colours + the theme variant (candy chrome)
void showEgg(int warmth, bool back);     // the egg screen (0..100 warmth: cracks at 33 / 66 / 90); back = with its back arrow (safer-choices D5)
void setLatched(int id, bool latched); // action-bar latched ring (ids 0..4: feed drink play clean book)
bool night();
// The firmware's animations on the rig (design D7): the species' food / snack, the glass, a
// stand-in square for the kick ball, and the real thought bubble (anim::showThought). Same timing
// and cues as src/anim/engine.cpp / src/main.cpp.
void playEat(uint32_t now_ms, int kind = 0);   // 0 the meal, 1 the snack, 2 the drink (anim::showEat)
void playKick(uint32_t now_ms);
void playDaydream(uint32_t now_ms, int index = 0);   // the real thought bubble with the species' daydream `index`
void playWish(uint32_t now_ms, Wish w);             // the real thought bubble with the wish picture (main.cpp's)
void playIdea(uint32_t now_ms, today::Idea i);     // the same bubble with today's idea and its idea mark (fresh-days-and-wardrobe D5)
// The morning dream (fresh-days-and-wardrobe D6, main.cpp's bubbleTick): the idea's picture, the visitor's icon or the
// daydream `index`, with the dream mark, for 5 s.
void playMorningDream(uint32_t now_ms, today::DreamKind kind, uint8_t what, int index);
void playPlug(uint32_t now_ms);                     // the same bubble with the battery's plug (battery-awareness D3)
// An idle look / tic by pose name (happy, happy2, happy3, blink, ears_up,
// ears_down, tail_left); unknown names are ignored, like on the board.
void playIdle(const char* name);
void playTrick(int kind, uint32_t now);   // a play::Trick index: flip, dance, wink, bow, peekaboo, wiggle, jump (a motion overlay on the rig)

// A re-attach after something scribbled over the arena: the rig re-copies its
// parts. (The picker no longer touches the arena; this stays as an arena check.)
void pickerRoundTrip();
// The picker's tile grid with every species' face from its parts (--faces).
void showFaces();
// The same grid as the firmware's picker with names and eggs (hatch-and-grow 3.5): tile 0 is the
// current animal (pink ring) hatched and named "Bao", tile 1 hatched with its default name, the
// rest unhatched eggs in their own look, and the last tile a dimmed sleeping egg (no parts rig).
void showPickerNames();
// The firmware's picker with each tile's badge (every-animal-alive D9): tiles hatched with food, moon, house and
// none (the active tile ringed), the rest eggs with none. all = every badge kind in eight tiles.
void showPickerBadges(bool all);
// The firmware's picker as buildPicker lays it out (a centred flex column: title, tile grid, bottom row), with the
// battery icon at the end of the row from ui/pickerbattery (the firmware's own call) for a Monitor settled at `mv`
// (battery-awareness D4; 0 = no cell: no icon). `more` adds the "more" button, as the firmware shows it past eight
// animals: the widest row. The sim cannot run buildPicker, so this row is a copy: its widths come from the same numbers.
void showPickerBattery(int mv, bool more);
// The naming keypad (hatch-and-grow 3.2), pre-filled; accents = the accent pad open; rename = with the back arrow;
// ask = OK pressed: the question "Heet ik ...?" (safer-choices D6).
void showNamepad(const char* prefill, bool accents, bool rename, bool ask);
// The picker's question before an egg, as buildPicker lays it out, with question::row (safer-choices D4).
void showEggAsk();
// The wardrobe (fresh-days-and-wardrobe D8), built by ui/wardrobe (the firmware's own panel) for an animal at
// life::Stage `stage` with these gift bits (a grown-up's style is the style gift's), `milestones` milestones
// (0..4, every piece up to it owned) and `ideas` ideas come true, on `page` (0-based). `practice` = the grown-up
// care counts toward the tiara, sweatband, nightcap and chef hat (baths, plays, books, snacks; a count at its
// need earns the accessory, as life::notePractice does; the own style's is ignored), nullptr = all 0. `worn` = a
// life::Piece value to choose (0 = "nothing"), -1 = auto. The pet wears the worn piece; a tap (--pointer X,Y
// --press) on a tile wears it with its pop, as on the board.
void showWardrobe(uint8_t gifts, int stage, const int practice[4], int milestones, int ideas, int page, int worn);
// A species swap away and back: detach (a sprite species takes over and
// scribbles the pose buffer), then attach the part set again.
void swapRoundTrip();

// Candy chrome (candy-redesign groups 3-6): the real top bar and effects.
void setNeeds(int hunger, int thirst, int fun, int hygiene);     // hearts + the low hop (< 30)
void setHudText(const char* name, const char* age, const char* badge);   // null = leave as is
void setRest(int id, int step);          // a resting care button (need-pacing D5): ids 0 feed, 1 drink; step 0..24
// The firmware's real scene (before begin()): ui::buildScene's biome with the grove's unlocks for
// `groveDays` good-care days, the five room tiles, the pet on the overlay, the arrow tabs and dots.
void useScene(int groveDays);
bool scene();
void setRoom(int room);                  // --scene: show room (rooms::Room) and its bar page
void showGroveBall(bool on);             // --scene: the kick ball resting in the grass
// --scene: today's visitor in the Grove (fresh-days-and-wardrobe D7), the firmware's ui/visitor on its core/critter
// path; a press on it (--pointer X,Y --press) goes through LVGL and grove_view's press handler to its move and the
// pet's hearts, as main.cpp's onVisitorTap (no save, no leave: those are main's).
void showVisitor(today::Scene kind);
// --scene, the visitor shown and placed: main.cpp's onVisitorTap for a free pet, at `now` (the pet's visit start on the
// fake clock): the pet's grove visit (play::visitPose, with play::visitReach) and the visitor's moment on the front twin
// (visitor_view::startMoment with the pet's box and head), both from the same clock. False when it can't start.
bool startMeet(today::Scene kind, uint32_t now);
void meetReport(const char* name, int meetT);   // after the last frame: prints the visitor's middle and the pet's head (the numbers behind the PNG)
void playWeather(uint32_t now_ms, forecast::Thought t);   // --thought: a weather thought, as bubbleTick shows it
// --cover, --rainbow, --puddle: a forecast's sky and ground (real-weather D8), as main.cpp's weatherTick sets them
void showSky(ui::Cover cover, bool rainbow, grove_view::Wet lying);
// --scene: the day's weather (fresh-days-and-wardrobe D7), main.cpp's ui::setWeather: rain (drops, the puddle), wind
// (blown leaves, the grass x2) or a snow day (flakes, the snow pile); a press on the puddle or pile ripples / puffs it.
void showWeather(today::Weather w);
void setBarPage(int page);               // the action bar's page (grove-and-rooms D3): rooms::Room, 5 = the Grove while away
void setStars(int count, bool sparkle, uint32_t now_ms);   // the Grove's six-star bar (grove-steady-care D6): today's count, the newest gold star twinkling
void setNotNow(int id);                  // a "not now" (pale) button, by ui::Btn id
void setMarker(bool on);                 // the animals button's marker dot (every-animal-alive D9); on the Grove's pages (--scene)
void showBath(int pct, int sx, int sy, uint32_t now_ms);   // the sponge bath: a bar at pct, the sponge at (sx, sy) (play-and-games 3)
void showBedtime(bool lay);              // bedtime: blanket (folded, or laid on the pet) + lamp (play-and-games 4)
void showSleepBlanket();                 // the blanket over a sleeping pet, no lamp
void startCatch(uint32_t now_ms);        // catch the food (play-and-games 6): the round runs from tick()
void startMemory(uint32_t now_ms, int solvePairs, int flipTo);   // memory (7): optionally pairs already found, or one card up
void showGame(const char* title);        // the game shell: bars hidden, close control, a title
void fxBurstAt(int kind, int n, int x, int y);   // a few particles at the finger (the cuddle heart)
void fxBurst(int kind, int n);              // 0 hearts, 1 stars, 2 sparkles at the middle of the scene
// Seasons / special days / birthday (candy-redesign group 7): the date the firmware
// would read from the clock. setBirthday before setDate; month 0 = no birthday.
void setDate(int month, int day);
void setBirthday(int month, int day, const char* name);
void setLanguageEn(bool en);
void fxSay(const char* text);               // picture bubble beside the head (text optional)
void fxBanner(const char* text);            // celebration banner (queued like the firmware)

PetRig& rig();
uint32_t arenaBytes();

}  // namespace app
