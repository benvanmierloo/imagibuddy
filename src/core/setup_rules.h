#pragma once
#include <stddef.h>
#include <stdint.h>
#include "care.h"

// First-time setup deep-sleeps after this long with no touch, BOOT press or joined
// phone (setup-deep-sleep D4). A macro, like SETTINGS_IDLE_MS, so `-DSETUP_SLEEP_MS=N`
// overrides it: write it unqualified, not setup_rules::SETUP_SLEEP_MS.
#ifndef SETUP_SLEEP_MS
#define SETUP_SLEEP_MS (5UL * 60 * 1000)
#endif
// The setup page on the home network counts as open this long after the device last heard from it
// (two-step-setup D7): a locked phone, or one in another app, sends nothing.
#ifndef SETUP_PAGE_OPEN_MS
#define SETUP_PAGE_OPEN_MS (5UL * 60 * 1000)
#endif

// Hardware-free setup rules (first-time-setup D9): the POD the setup page fills
// and the settings blob stores, plus validation and fallbacks. No Arduino or NVS
// includes, so `bun native` can test it.
namespace setup_rules {

static constexpr int      MAX_BREAKS   = 6;        // typed school-holiday ranges: saved, so not care::MAX_BREAKS
static constexpr int      NAME_MAX_CP  = 12;       // child's name, code points
static constexpr uint16_t UNSET_MIN    = 0xFFFF;   // schedule minute: use the compiled default
static constexpr uint8_t  UNSET_DAYS   = 0xFF;     // school-day mask: use the compiled default
static constexpr int16_t  BRUSSELS_LAT100 = 5085, BRUSSELS_LON100 = 435;

// FROZEN: the settings blob body of settings v1 (one school window for every day), as
// on-device NVS still holds it. Never edit: it is only read, then converted by upgradeV1()
// (per-day-school-times D3). The static_asserts below pin the exact byte layout.
struct SetupValuesV1 {
  uint8_t  lang;
  char     childName[25];
  uint8_t  birthMonth, birthDay;
  uint16_t birthYear;
  char     ssid[33];
  char     pass[65];
  char     tzIana[41];
  char     tzPosix[48];
  int16_t  lat100, lon100;
  uint8_t  schoolDays;
  uint8_t  pad;
  uint16_t schoolStartMin, schoolEndMin, bedMin, wakeMin;
  care::DateRange breaks[MAX_BREAKS];
};
static_assert(sizeof(SetupValuesV1) == 280, "SetupValuesV1 is the frozen v1 blob body");
static_assert(offsetof(SetupValuesV1, ssid) == 30, "v1 layout");
static_assert(offsetof(SetupValuesV1, pass) == 63, "v1 layout");
static_assert(offsetof(SetupValuesV1, tzIana) == 128, "v1 layout");
static_assert(offsetof(SetupValuesV1, tzPosix) == 169, "v1 layout");
static_assert(offsetof(SetupValuesV1, lat100) == 218, "v1 layout");   // (one padding byte at 217)
static_assert(offsetof(SetupValuesV1, lon100) == 220, "v1 layout");
static_assert(offsetof(SetupValuesV1, schoolDays) == 222, "v1 layout");
static_assert(offsetof(SetupValuesV1, schoolStartMin) == 224, "v1 layout");
static_assert(offsetof(SetupValuesV1, schoolEndMin) == 226, "v1 layout");
static_assert(offsetof(SetupValuesV1, bedMin) == 228, "v1 layout");
static_assert(offsetof(SetupValuesV1, wakeMin) == 230, "v1 layout");
static_assert(offsetof(SetupValuesV1, breaks) == 232, "v1 layout");

// Everything a grown-up sets on the page. Mirrors the settings blob (D8, v2) without
// its header (magic, version, flags), so the blob is { header, SetupValues }.
// Identical to SetupValuesV1 up to schoolDays/pad; only the school times grew to per-day.
struct SetupValues {
  uint8_t  lang;                    // 0 = NL, 1 = EN (UI_LANG_*)
  char     childName[25];           // <= 12 code points, UTF-8, NUL-terminated; "" = unset
  uint8_t  birthMonth, birthDay;    // month 0 = unset
  uint16_t birthYear;               // 0 = unset
  char     ssid[33];                // "" = no network (no boot sync)
  char     pass[65];
  char     tzIana[41];              // browser zone name, "" = unknown
  char     tzPosix[48];             // derived or overridden POSIX rule, "" = compiled default
  int16_t  lat100, lon100;          // sky city, degrees x100
  uint8_t  schoolDays;              // weekday bitmask, Sun = bit 0; UNSET_DAYS = default
  uint8_t  pad;
  uint16_t schoolStartMin[7];       // per weekday, indexed by wday (Sun = 0); UNSET_MIN = default
  uint16_t schoolEndMin[7];         // per weekday; a day's pair falls back as a whole (D4)
  uint16_t bedMin, wakeMin;                                 // UNSET_MIN = default
  care::DateRange breaks[MAX_BREAKS];                       // yyyymmdd inclusive; 0 = unused
};
static_assert(sizeof(SetupValues) == 304, "SetupValues is the v2 blob body: a layout change needs a new version + upgrade");
static_assert(offsetof(SetupValues, schoolStartMin) == 224 && offsetof(SetupValues, schoolEndMin) == 238 &&
              offsetof(SetupValues, bedMin) == 252 && offsetof(SetupValues, breaks) == 256, "v2 layout");

// All fields unset: empty strings, compiled-default schedule (every day UNSET), Brussels sky, NL.
SetupValues emptyValues();

// v1 -> v2 (D3), pure: every field copied as is; the single school start/end goes to all
// seven days (UNSET stays UNSET). Padding is zeroed.
SetupValues upgradeV1(const SetupValuesV1& o);

// Child's name: UTF-8; A-Z, a-z, U+00C0..U+00FF except x/÷ (U+00D7, U+00F7),
// space, hyphen, apostrophe (a phone's ’ counts as '); 1..12 code points after
// trimming spaces. cleanName writes the trimmed name (’ -> ') into out.
bool cleanName(const char* utf8, char* out, size_t outSize);
bool validName(const char* utf8);

// Why a name is refused: nullptr = fine, else "required" / "length" / "letters"
// (error codes the page translates).
const char* nameError(const char* utf8);

bool validDate(int y, int m, int d);         // a real calendar date, years 1900..2100
bool validYmd(uint32_t ymd);                 // yyyymmdd form of validDate

// care::defaultSchedule() with each stored field that is valid (bed != wake, a real
// birthday, ordered real break dates); invalid = default. School times are taken per
// weekday (D4): a day's stored pair only when both are set and start < end <= 24:00,
// else that day keeps both compiled times. One bad day never resets the others.
care::Schedule schedule(const SetupValues& v);

// The birthday to celebrate: the stored date when it is a real one, else the compiled
// CARE_BIRTHDAY_MONTH/DAY (0 = none, the shipped default). False with month = day = 0 when
// there is none: never a placeholder date (1 Jan used to be a false birthday every New Year).
bool birthday(const SetupValues& v, uint8_t& month, uint8_t& day);

const char* greetingName(const SetupValues& v);   // the child's name, or "" when unset/invalid

// Light POSIX TZ syntax check (D7/D9): std name + offset, optional DST name
// (+ offset) with two Mm.w.d[/time] rules. Names are letters or <...>.
bool validPosixTz(const char* rule);
static constexpr const char* BRUSSELS_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";

// IANA zone -> sky city (degrees x100). False (and Brussels) when not listed.
bool skyCity(const char* iana, int16_t& lat100, int16_t& lon100);

// --- the setup page's forms, parsed + validated off-device (D5/D6; two-step-setup D4) ---
struct Form {                                          // form-field lookup; nullptr = field absent
  const char* (*get)(void* ctx, const char* key);
  void* ctx;
};

// Step one's POST /wifi: only the network. `current` = the stored values.
struct WifiResult {
  char ssid[33], pass[65];                             // the network to try (valid only when ok)
  const char* errSsid;                                 // error code per field, nullptr = fine
  const char* errPass;
  bool ok;
  bool changed;                                        // differs from `current`
};
// Fields: ssid, pass. An empty pass keeps current's password for the same network; for another
// network it means an open one, refused when netSecured (the scan says it has a password).
WifiResult parseWifi(const Form& f, const SetupValues& current, bool netSecured);

// POST /save: everything but the network.
enum Field : uint8_t { F_NAME, F_BIRTH, F_TZ, FIELD_COUNT };
extern const char* const FIELD_KEYS[FIELD_COUNT];     // "name", "birth", "tz"

struct FormResult {
  SetupValues v;                                       // the values to store (valid only when ok)
  const char* err[FIELD_COUNT];                        // error code per field, nullptr = fine
  bool ok;
  bool holiday;                                        // "holiday" = 1: send the pet to grandma's (settings mode)
};

// Fields: lang (nl|en), name, birth (YYYY-MM-DD), tz (POSIX), tzIana,
// and the optional schedule: days (bitmask 0..127), s0..s6 / e0..e6 (each weekday's
// school start / end, HH:MM, index = wday, Sun = 0), bed, wake (HH:MM), b0f/b0t .. b5f/b5t
// (YYYY-MM-DD). When `days` is sent the whole section is taken: an empty or unparseable
// time becomes UNSET for that one value (schedule() then falls that day back to the
// compiled times, D4). Without `days` the schedule of `current` (every day's times
// included) is kept. Invalid optional values fall back to the defaults (UNSET).
// The network of `current` is always kept: an ssid or pass in this form is ignored.
// holiday=1 sets FormResult::holiday (the caller ignores it outside settings mode).
FormResult parseForm(const Form& f, const SetupValues& current);

// --- setup mode's phases (two-step-setup D1), a pure table ---
enum class SetupPhase : uint8_t {
  Step1,      // own network, the page asks only for the Wi-Fi
  Trying,     // joining the home Wi-Fi
  Step2,      // home network, the rest of the page
  Help,       // still on the home network: why the phone may not reach the pet
  Failed,     // the join failed: fix it, or go on without
  Offline,    // own network, the full form
};
enum class SetupEvent : uint8_t {
  WifiSent,     // step one's form was accepted
  Joined, JoinFailed,
  FixWifi,      // Failed: "Fix Wi-Fi"
  GoOffline,    // Failed: "Continue without Wi-Fi"; Help: go on without internet
  NotWorking,   // Step2: "Not working?"
  TryAgain,     // Help: show the code again
  ChangeWifi,   // Step2: the page asks for another network
};
SetupPhase setupStart(bool haveNetwork);                // a stored network is tried first, else step one
SetupPhase setupNext(SetupPhase p, SetupEvent e);       // an event that means nothing in `p` changes nothing

// --- the page's address on the home network (two-step-setup D3): /<code>/... ---
static constexpr int CODE_LEN = 6;
enum class CodePath : uint8_t { Refused, NoSlash, Ok };
// Ok: `rest` points at the part after the code, "/" or "/cfg.json". NoSlash: exactly "/<code>", as a
// grown-up types it; the page needs the slash for its relative addresses. Anything else is refused.
CodePath matchCode(const char* path, const char* code, const char*& rest);

// --- the BOOT button hold (D13), as a pure state machine fed the debounced level ---
static constexpr uint32_t BOOT_HINT_MS  = 3000;    // hint overlay; a release from here opens settings
static constexpr uint32_t BOOT_ERASE_MS = 10000;   // the erase screen opens at once (no release needed)
static constexpr uint32_t BOOT_WAKE_GRACE_MS = 150;  // a wake mark also covers a press starting this soon (debounce is 50)
// Sleep is last so the older values keep their numbers.
enum class BootAct : uint8_t { None, Hint, Settings, Erase, Cancel, Sleep };
struct BootHold {
  bool     down = false;
  uint32_t since = 0;
  bool     hinted = false, erased = false;
  bool     wake = false;      // the press down now (or one starting within the grace of wakeAt) woke the device
  uint32_t wakeAt = 0;        // when it was marked
};
// Call every poll. Hint once at 3 s held; Erase once at 10 s; on release: Settings
// when held 3..10 s, Cancel when a hint was shown but no action (closes it), else
// Sleep (setup-deep-sleep D5: a short press means "sleep now"). A waking press
// (bootHoldMarkWake) gives None instead of Sleep; its holds work as usual.
BootAct bootHoldStep(BootHold& h, bool pressed, uint32_t nowMs);
// Mark the press that woke the device: it applies to the press down now, or to one
// that starts within BOOT_WAKE_GRACE_MS of the mark, and clears at that press's
// release. Dropped (at the next step) when no press starts within the grace, so a
// stray mark cannot eat a later short press. Wrap-safe; a mark a few ms ahead of
// the step's `now` still counts as just made.
void bootHoldMarkWake(BootHold& h, uint32_t nowMs);

// --- setup mode's idle decision (setup-deep-sleep D4), a pure function of the clocks ---
static constexpr uint32_t SETUP_DIM_MS = 2UL * 60 * 1000;   // dim after this long with no touch or BOOT press
// (SETUP_SLEEP_MS, the deep-sleep limit, is the macro at the top of this file.)
enum class SetupIdle : uint8_t { Awake, Dim, Sleep };
// Dim: lastActivity (touch or BOOT) is SETUP_DIM_MS old, whoever is joined. Sleep:
// first-time setup only, not busy (Wi-Fi check running or a save pending), and
// both lastActivity and lastPhone (the last time a phone was joined) are sleepMs
// old, i.e. sleepMs after the later of the two. Sleep wins over Dim. Settings
// mode (firstTime false) never sleeps here. sleepMs defaults to SETUP_SLEEP_MS;
// setup mode passes a runtime limit so the DEBUG_KEYS `i` key can shorten it to 60 s.
// Wrap-safe (elapsed = now - t on uint32); a stamp slightly ahead of `now` counts as 0 ms old.
SetupIdle setupIdle(uint32_t now, uint32_t lastActivity, uint32_t lastPhone, bool busy, bool firstTime,
                    uint32_t sleepMs = SETUP_SLEEP_MS);
// On the home network the phone is no counted station (two-step-setup D7): its page counts as open until openMs
// after the last request. The lastPhone stamp for setupIdle: `now` while it is open, then the moment it closed.
uint32_t pageOpenStamp(uint32_t now, uint32_t lastRequest, uint32_t openMs = SETUP_PAGE_OPEN_MS);

}  // namespace setup_rules
