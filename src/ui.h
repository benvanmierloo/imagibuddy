#pragma once
#include <lvgl.h>
#include "pet.h"
#include "core/sky.h"          // SkyPhase enum + pure solar/phase math (native-tested)
#include "species/registry.h"  // active-species descriptor (geometry accessors below)
#include "render/draw.h"       // DrawCtx + primitives
#include "core/text.h"         // tr(): NL/EN string table
#include "core/today.h"        // today::Weather (setWeather)
#include "ui/rect.h"           // Rect

// The scene is an LVGL object tree (design D4), created ONCE at boot and only
// moved / shown / invalidated afterwards. Back to front (spec "Layered scene
// order"): sky+ground+stars layer, sun/moon, trees layer, the grove's treehouse / pond / swing
// (ui/grove), decor, clouds, birds, critters, poop, grass layer, the grove's flowers (all on the Grove tile) — then (created by main/anim,
// on the overlay) the pet image and the foreground effects — then the controls.
// Each indoor tile holds its backdrop (ui/interiors) and its own four poop objects.

// Live sky/ground colours for the current phase, from the active biome palette.
extern uint16_t SKY_COLOR;
extern uint16_t GROUND_COLOR;

void setSkyPhase(SkyPhase p);   // restyle from the biome palette + invalidate the scene
SkyPhase currentSkyPhase();
void setSun(int cx, int cy);     // by day: the sun, at this centre (moved in animateScenery)
void setMoon(float phase);       // at night: the moon, at its one place (real-weather D10), with core/moon's shape
void drawMoon(DrawCtx& dc, int cx, int cy, int r);   // the moon of setMoon() (the Grove's, and the indoor windows')

// Active-species geometry (AD-11) — read from the descriptor at runtime.
inline int spriteW()  { return activeSpecies().geom.w; }
inline int spriteH()  { return activeSpecies().geom.h; }
inline int spriteX()  { return activeSpecies().geom.x; }
inline int spriteY()  { return activeSpecies().geom.y; }
inline int horizonY() { return activeSpecies().geom.horizonY; }

namespace grove_view { enum class Wet : uint8_t; }   // ui/grove.h
namespace ui {

// Where poop sits (grove-and-rooms D5): the same four spots in every room, each in that room's own
// layer. (x, y) is the anchor, the base coil's centre; the object's box is POOP_W x POOP_H with the
// anchor at (+13, +15). Indoor furniture keeps off these boxes (ui/interiors).
constexpr int POOP_W = 26, POOP_H = 22;
constexpr int POOP_X[Pet::MAX_POOP] = {48, 48, 264, 264};
constexpr int POOP_Y[Pet::MAX_POOP] = {162, 186, 162, 186};

// --- scene ---
// The world (grove-and-rooms D1): sceneRoot holds a horizontal 5-tile tileview (the rooms, see
// ui/rooms.h; the Grove tile holds the scenery below) and, above it, the overlay: a plain
// non-clickable full-screen container for everything that must not slide (pet, foreground,
// effects, pet hit object, sponge, blanket, lamp, room tabs and dots). Presses outside the
// overlay's clickable children fall through to the tile below.
void buildScene(lv_obj_t* screen);   // sceneRoot, tileview, Grove tile layers up to the grass, overlay
lv_obj_t* sceneRoot();               // the whole world (tiles + overlay): hidden while the picker / keypad / memory board cover it
lv_obj_t* tileview();                // the rooms' tileview (scrolled only by rooms::go)
lv_obj_t* roomTile(int room);        // one room's tile (rooms::Room order); the Grove tile = groveTile()
lv_obj_t* groveTile();               // parent of the grove scenery (sky, trees, decor, movers, poop, grass)
lv_obj_t* overlay();                 // parent of the pet + foreground and every other non-sliding object
void onSpeciesChanged();             // re-latch per-biome state + repaint (after a swap)
void repaint();                      // invalidate the whole scene (phase change, swap)
void setPhase(uint32_t now);         // breeze phase for grass/clouds/birds/critters
void animateScenery();               // move movers / sway grass (LVGL redraws what changed); nothing unless the Grove is shown
void setScenery(bool on);            // game mode hides clouds / birds / critters / grass / trees
void setWind(bool on);               // the wind day (fresh-days-and-wardrobe D7): the grass sways twice as far; change-only
// The day's weather (fresh-days-and-wardrobe D7; daily-surprises "Weather"), change-only, logs "[today] weather W":
// rain = fx drops, snow = flakes, wind = blown leaves, None = the
// season's drift again. The drift replaces the season's (fx::setWeather), whose horizon props stay; pauseAmbient
// still holds it indoors. main's gate (weatherTick) and the sim call it. With a forecast the grass and what lies on
// the ground have their own time: windy = the grass x2 (also in the rain), lying = the puddle or the snow pile.
void setWeather(today::Weather falling, bool windy, grove_view::Wet lying);
void setWeather(today::Weather w);   // a whole random weather day: rain + puddle, snow + pile, or wind + leaves
// The forecast's sky (real-weather D8, D9), change-only, logs "[grove] sky ...". Clear = no drifting clouds; Few = the
// usual ones, also without a forecast; Overcast = the biome's colours turned grey with a cloud bank, and no sun, moon,
// stars or butterfly (the indoor windows follow). The rainbow stands behind everything.
enum class Cover : uint8_t { Clear, Few, Overcast };
void setSky(Cover c, bool rainbow);
bool overcast();
today::Weather weather();
void setPoops(uint8_t count);        // the same count in every room's tile (D5)
// The rooms hook (D6, main's onRoomChange): the scenery and the season's drifting particles run only while
// the Grove is the room shown (ui.cpp keeps the flag and does not link rooms.cpp: the desktop sim builds ui.cpp).
// Leaving the Grove stops the ambient drift; returning re-places the movers and lets it drift again.
// Logs "[rooms] scenery paused|running".
void roomChanged(int from, int to);
#ifdef DEBUG_KEYS
void sceneryStatus();                // '[rooms] scenery ...': shown?, passes run so far, live particles (drift and bursts), a cloud's x
#endif

// --- controls (D6) ---
// Action ids for the round action bar (ui/actionbar.h; the table and its room pages are ACTIONS[] in
// main.cpp). FEED and DRINK stay 0 and 1 (the simulator's --rest flag).
enum Btn {
  BTN_FEED, BTN_DRINK, BTN_SNACK,       // Kitchen
  BTN_CLEAN, BTN_MEDS,                  // Bathroom (CLEAN = the bath)
  BTN_BEDTIME, BTN_BOOK,                // Bedroom
  BTN_CATCH, BTN_MEMORY, BTN_QUICK,     // Games corner
  BTN_HOME, BTN_ANIMALS,                // Grove (call-home only while away)
  BTN_WARDROBE,                         // Bedroom, third (fresh-days-and-wardrobe D8; appended: the ids above keep their numbers)
  BTN_COUNT
};
void buildControls(lv_obj_t* screen);   // status line (the action bar is ui/actionbar)
void setStatus(TextId id);           // centred status line (TextId::Msg*); TextId::Count hides it
void relabel();                      // re-apply tr() to every table-backed label (after setLanguage)

}  // namespace ui

// --- procedural art shared by scene + foreground (screen coords, DrawCtx) ---
void drawAcaciaTree(DrawCtx& dc, int x, int baseY);           // giraffe biome tree hook
void drawApple(DrawCtx& dc, int x, int y, int r);              // eat fallback (species with no food sprite)
void drawSparkle(DrawCtx& dc, int x, int y, int s, uint16_t color);
void drawButterfly(DrawCtx& dc, int x, int y, bool flapOpen);
void drawBubble(DrawCtx& dc, int x, int y, int r);
void drawKite(DrawCtx& dc, int x, int y, int tailPhase);
void drawZ(DrawCtx& dc, int x, int y, int s, uint16_t color);  // sleep Z, s = 1..3
