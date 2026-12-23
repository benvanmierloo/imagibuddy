#pragma once
#include <stdint.h>
#include "../core/care.h"
#include "../core/setup_rules.h"
#include "../core/place.h"
#include "../core/holidays.h"

// Grown-up settings (first-time-setup D8/D11): NVS namespace "setup", key "cfg",
// one versioned blob, kept apart from every pet save. begin() reads it once into
// RAM and closes the handle; writers are setup mode (Save, a joined Wi-Fi, Later)
// and the dev seed. The pet's save::tick never touches it.
namespace settings {

void begin();                     // read the blob once: v2, or a v1 blob upgraded in RAM (no write); else no settings
bool present();                   // a valid blob was read or written
bool complete();                  // setup finished (or postponed with Later)
bool holidayPending();
bool seeded();                    // written by the developer seed (SETUP_SKIP)

const setup_rules::SetupValues& values();   // stored values, or emptyValues() when none

// Write the values (flags kept; a first write starts with every flag clear).
bool save(const setup_rules::SetupValues& v);
// The network alone, as soon as it was joined (two-step-setup D2): everything else and the flags stay, and nothing
// is written when it is the stored one. Without settings yet, the rest stays unset and setup not complete.
bool saveNetwork(const char* ssid, const char* pass);
bool setComplete(bool on);
bool setHolidayPending(bool on);
bool setSeeded(bool on);
[[noreturn]] void factoryReset(); // D15: erase the whole NVS partition (settings + every pet key), then restart
bool forget();                    // remove the blob ("no settings"; dev re-seed / tests)

// Read-only accessors for other features (D11).
const char* childName();                          // "" when unset (UTF-8)
bool birthday(uint8_t& month, uint8_t& day);      // stored date, else CARE_BIRTHDAY_* (0 = none); false + 0/0 = none
uint8_t language();                               // UI_LANG_NL / UI_LANG_EN; UI_DEFAULT_LANG with no settings
const char* posixTz();                            // "" when unset (caller keeps its compiled fallback)
float lat();                                      // the home town's, else the time zone's city
float lon();
bool home(int16_t& lat10, int16_t& lon10);        // the home town's position in tenths of a degree; false = none set
// The home town (real-weather D5): its own record ("setup"/"place"), read once on the first call.
const place::Place& town();                       // country "" = none
bool saveTown(const place::Place& p);             // country "" removes it
// The school region and the holidays found for it (school-holidays D2): its own record ("setup"/"hols"), as the town's.
const holidays::Record& school();                 // country "" = no region
bool saveSchool(const holidays::Record& r);       // country "" removes it; an unchanged one is not written
care::Schedule schedule();                        // settings over care::defaultSchedule(), typed holidays over found ones

}  // namespace settings
