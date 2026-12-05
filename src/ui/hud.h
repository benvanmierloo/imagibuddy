#pragma once
#include <stdint.h>
#include <lvgl.h>

// Candy top bar (openspec candy-redesign D4): a rounded cream/navy strip over
// the sky (top corners off-screen, 26 px visible) with the pet's name, age and
// an optional badge on the left, and four care meters (need-pacing D6: a 12 px
// need icon + a 30 x 8 px colour bar on a track) on the right. The meters have a
// FIXED position, so a long name or a badge only ever shrinks the left cluster.
// Hardware-free (LVGL only): the simulator builds this file too. Everything is
// created once in build(); afterwards only text, bar width / colour / hidden and
// translate_y change.
namespace hud {

constexpr int HEIGHT = 26;   // visible height; chrome-free scene area starts below it

// Build the bar on `screen`, after the scene (so it draws over it).
void build(lv_obj_t* screen);

void setName(const char* name);    // LONG_DOT: shrinks first, never pushes the meters
void setAge(const char* age);      // null / empty hides it (hatch-and-grow fills it)
void setVisible(bool visible);     // the whole bar (the egg screen hides it)
void setBadge(const char* badge);  // null / empty hides it; a sun-coloured pill ("school")
// A short-lived badge text (a room's name on arrival, grove-and-rooms D4c), shown for `ms` and
// then the badge goes back to what setBadge last set. Ignored while setBadge's badge shows
// (the room name never replaces "school"); a later setBadge ends it at once. Expires in tick().
void flashBadge(const char* text, uint32_t ms);

// Hunger, thirst, fun, hygiene (0-100). The bar length is proportional to v and its
// colour follows the level (core/meter.h: green from 60, yellow from 30, red below
// 30); 0 shows only the track, 1 a small stub. A need under `lowThreshold` also makes
// its icon hop. Touches LVGL only when a bar's pixel width or level changes.
void setNeeds(const uint8_t v[4], uint8_t lowThreshold);

// The low-need hop, driven by the loop's clock (no lv_anim: no per-effect heap).
void tick(uint32_t now);

}  // namespace hud
