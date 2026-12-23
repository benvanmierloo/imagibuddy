#pragma once
#include <stdint.h>
#include <lvgl.h>

// Season / special-day / birthday decor (openspec candy-redesign D9). The date
// logic is core/season.*; this is the scene side: a full-screen custom-draw layer
// (snow drifts, bunting, twinkling lights), the cake and pumpkin props, the
// season's ambient drift (fx::setAmbient) and the once-a-day greeting banner.
// Hardware-free (LVGL + core), so the desktop simulator builds it too.
//
// Heap rules: everything is created once in build() and only shown / hidden /
// invalidated afterwards. Until setDate() is called (the date is unknown, e.g.
// WiFi never synced) nothing seasonal shows.
namespace decor {

// Boot: `sceneRoot` is ui::groveTile() (the decor belongs to the grove, never drawn
// indoors); call right after the trees layer so the decor sits behind clouds, poop,
// grass and the pet.
void build(lv_obj_t* sceneRoot);
void setHorizon(int y);                  // the sky / ground split (snow drifts line it); per species

// The local date (month 1-12, day 1-31): applies season::decorFor + fx::setAmbient
// and arms the day's greeting (once per date, tracked in RAM).
void setDate(int month, int day);
void rearm();                            // forget the greeted date (debug date cycling)
// The date as setDate last gave it (the debug date override too): known at all, and in the snow season (snow
// falling, the drifts: Dec-Jan and the second half of February). The wet day resolves to a snow day from these
// (today::weatherOf); without a clock it is never snow.
bool dateKnown();
bool snowSeason();
// While a forecast covers now (real-weather D8), flakes fall only when it says so: the season's rest, its drifts stay.
void holdSnow(bool on);                  // change-only

// Once per loop(), before lv_timer_handler(). `canGreet`: the screen is bright and
// the picker is closed; the pending greeting fires on the first such call.
void tick(uint32_t now, bool canGreet);
// The day's greeting is armed and has not fired yet (the morning dream waits for it, fresh-days-and-wardrobe D6;
// once it fires, fx::bannerBusy() covers it).
bool greetingPending();

// Birthday and child's name. On the board they come from settings:: (the grown-ups'
// setup, falling back to CARE_BIRTHDAY_*); setBirthday() overrides them (simulator,
// DEBUG_KEYS). month 0 = no birthday.
void setBirthday(int month, int day, const char* name);
bool birthdayInfo(int& month, int& day, const char*& name);

}  // namespace decor
