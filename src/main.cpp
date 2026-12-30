#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <WiFi.h>
#include <time.h>
#include <lvgl.h>
#include <esp_heap_caps.h>   // heap_caps_get_largest_free_block (heap logs)
#include "pet.h"
#include "ui.h"
#include "core/moon.h"
#include "io/save.h"
#include "io/play_save.h"
#include "io/grove_save.h"
#include "io/wardrobe_save.h"
#include "io/today_save.h"
#include "io/update_check.h"   // the nightly look for a newer version, and the picker gear's dot (update-notice)
#include "io/holidays.h"
#include "io/weather.h"
#include "core/today.h"
#include "core/grove.h"
#include "core/herd.h"
#include "anim/engine.h"
#include "anim/pet_view.h"
#include "render/display.h"
#include "render/frame_prof.h"
#include "ui/namepad.h"
#include "ui/question.h"
#include "ui/taps.h"
#include "core/tap.h"
#include "ui/wardrobe.h"   // the wardrobe panel (fresh-days-and-wardrobe D8): built on open, like the keypad
#include "ui/visitor.h"    // the day's visitor in the Grove (fresh-days-and-wardrobe D7)
#include "rig/face_icon.h"   // picker tiles: each species' face from its parts
#include "core/care.h"
#include "core/power.h"
#include "core/battery.h"
#include "core/rest.h"
#include "core/setup_rules.h"
#include "care_config.h"
#include "io/settings.h"
#include "setup/setup_mode.h"
#include "setup/grownups.h"
#include "ui/theme.h"
#include "ui/actionbar.h"
#include "ui/icons.h"
#include "ui/hud.h"
#include "ui/fx.h"
#include "ui/decor.h"
#include "ui/egg.h"
#include "ui/gift.h"
#include "ui/bath.h"
#include "ui/bedtime.h"
#include "ui/gameshell.h"
#include "ui/catchgame.h"
#include "ui/memorygame.h"
#include "ui/pethit.h"
#include "ui/pickerbadge.h"
#include "ui/pickerbattery.h"
#include "ui/rooms.h"
#include "ui/stars.h"
#include "ui/grove.h"
#include "core/play.h"
#include "play/tuning.h"
#include <esp_random.h>
#include <esp_sleep.h>     // light sleep (power-saving D5/D6)
#include <driver/gpio.h>
#include <esp_sntp.h>      // sntp_get_sync_status: a real NTP answer, not just a plausible kept clock
#include <esp_timer.h>     // esp_timer_get_time: the drift measure's monotonic clock
#include <sys/time.h>

// Developer seed values, injected from .env by tools/load_env.py (SEED_*; none in env:gift)
// and read only by devSeed() (first-time-setup D16). The running firmware reads settings::.
// Fallbacks: no network, Brussels time and sky.
#ifndef SEED_WIFI_SSID
#define SEED_WIFI_SSID ""
#endif
#ifndef SEED_WIFI_PW
#define SEED_WIFI_PW ""
#endif
#ifndef SEED_TZ
#define SEED_TZ "CET-1CEST,M3.5.0,M10.5.0/3"   // Europe/Brussels w/ DST
#endif
#ifndef SEED_LAT
#define SEED_LAT 50.85f
#endif
#ifndef SEED_LON
#define SEED_LON 4.35f
#endif

// TEMP: cycle all sky phases every few seconds, ignoring the real clock, so the
// day/night look can be verified without waiting for dusk. Set to 0 (then
// reflash) for normal time-driven behaviour.
#define DAYNIGHT_DEMO 0
#define DAYNIGHT_DEMO_MS 300   // ~29 s per simulated day at +15 min/step

// CYD resistive touch (XPT2046) on its own SPI bus
#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33

// Raw touch calibration — per-unit tunable (raw XPT2046 values run ~200..3800).
static const int TS_MINX = 200, TS_MAXX = 3700;
static const int TS_MINY = 240, TS_MAXY = 3800;
static const int SCR_W = 320, SCR_H = 240;
// Upright on the ESP32-32E board: its panel sits 180 degrees from the 2432S028R's (which used rotation 1),
// so the display turns with rotation 3 and the touch point is mirrored on both axes to match.
static const uint8_t TFT_ROTATION = 3;

TFT_eSPI tft = TFT_eSPI();
SPIClass touchSPI(VSPI);
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);

Pet pet;
anim::Engine engine;   // data-driven animation engine (owns the emotion-base pose floor, AD-5/AD-12)

// The parts arena: ONE block made first thing at boot (least fragmented heap)
// and never reallocated. The pet rig copies the active species' everyday
// (RAM-tier) parts into it on every attach; tools/cut_parts.py fails a species
// whose RAM tier exceeds it. All pose writes go through pet_view.
static const size_t ARENA_BYTES = 72000;
static uint8_t*  s_arena = nullptr;
static bool      s_wasHome = true;   // last frame's presence == Home (pet visible)

extern "C" void lv_image_cache_drop(const void* src);   // not in LVGL 9.6's public headers

// The kick ball rotates every frame, so it draws from RAM: the active species'
// const ball (src/art/<sp>_props.c) is copied into this fixed buffer when a kick
// starts. Allocated once at boot; a kick never allocates.
static const int    BALL_PX = 80;                       // ball image size (the cut tool's [[prop]] ball)
static const size_t BALL_BYTES = BALL_PX * BALL_PX * 3; // RGB565A8: 19,200 B
static uint8_t*       s_ballBuf = nullptr;
static lv_image_dsc_t s_ballDsc = {};
static lv_obj_t*      s_ballImg = nullptr;
static bool           s_ballOk = false;

uint32_t lastTick = 0;
// Every hatched animal that is NOT on screen (every-animal-alive D1): one live Pet each, static storage.
// `pet` stays the active animal. Every world-clock input to `pet` goes to s_herd next to it (D3).
static herd::Herd s_herd;
uint8_t  lastStats[4] = {255, 255, 255, 255};  // force first meter update
uint8_t  lastPoop = 255;                        // force first poop update

// LVGL assert (e.g. a draw-time malloc failure): log the heap, then reboot —
// a restart (state is saved every few seconds) beats a frozen screen. Marked as a crash in the power
// record, so inside the night it boots dark like a panic (power-saving D8).
static void powerRecMarkCrash();
extern "C" void lvAssertHook(void) {
  powerRecMarkCrash();
  Serial.printf("[lv-assert] usable=%u largest8bit=%u minusable=%u — restarting\n",
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
                (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT));
  Serial.flush();
  esp_restart();
}

// `free` / `minfree` (ESP.getFreeHeap) count ~50 KB of instruction RAM that malloc can't hand out: `usable` /
// `minusable` are what LVGL and everything else has left. The two minimums add up each region's own lowest
// point, not one moment: a worst case, too low after a boot that went online.
static void logHeap(const char* tag) {
  Serial.printf("[heap] %s: free=%u largest8bit=%u minfree=%u usable=%u minusable=%u\n", tag, (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), (unsigned)ESP.getMinFreeHeap(),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT));
}

// Eating animation state (the food/glass objects live in anim/engine).
static const uint32_t EAT_TOTAL = EAT_DROP_MS + EAT_BITE_MS * EAT_BITES;  // consts from engine.h
EatAnim eat;

// Repaint the pet for the given emotion (through pet_view: decode or the rig).
static void updateGiraffe(Emotion e) { engine.forcePose(e); }

// Full scene repaint after a day/night phase flip (controls are separate objects).
static bool s_pickerOpen = false;

// --- counted books (books-tricks-wishes D2/D3) ---
// A BOOK tap records one pending read (only when none is pending, so a read counts at most once);
// it is judged when Pet's Reading ends. A swap and opening the picker drop it. The per-slot gap
// stamp is RAM only: after a reboot the first book counts at once.
struct PendingRead { bool pending = false; bool startedOk = false; bool ignoreGap = false; int8_t slot = -1; };
static PendingRead s_read;
static const int BOOK_SLOTS = 8;                // the registry's fixed capacity (as the save blobs)
static uint32_t s_lastBookMs[BOOK_SLOTS] = {};
static uint8_t  s_haveBook = 0;                 // bit per slot: s_lastBookMs is valid

// Forget a stamp whose gap is over (bookCounts would count the next book either way), so a ~49.7-day-old
// stamp can never wrap back into "recent" and block a book. Once per loop pass, like Rest::clearIfReady.
static void clearOldBookStamps(uint32_t now) {
  if (!s_haveBook) return;
  for (int i = 0; i < BOOK_SLOTS; i++)
    if ((s_haveBook & (1u << i)) && now - s_lastBookMs[i] >= play_tune::BOOK_GAP_MS) s_haveBook &= (uint8_t)~(1u << i);
}

// --- interaction mode (play-and-games D2) ---
// One mode at a time. Entering a mode first exits the current one; a species swap forces Normal;
// the picker opens only in Normal. Catch and Memory are "game modes": the care clock is frozen
// (D5) by advancing lastTick without feeding pet.update. The per-mode enter/exit hooks (bath
// sponge, blanket, games) are added by their own groups inside modeExit/modeEnter. (The play menu's
// panel is gone: the Games corner's buttons start the games, grove-and-rooms D3.) Wardrobe (fresh-days-and-wardrobe
// D8) is the wardrobe panel: the needs keep running, and the party, reveal, bubbles and flourish wait (all need Normal).
enum class Mode : uint8_t { Normal, Bath, Bedtime, Catch, Memory, Wardrobe };
static Mode s_mode = Mode::Normal;
static bool inGameMode() { return s_mode == Mode::Catch || s_mode == Mode::Memory; }
static Rect petBox() { return Rect{(int16_t)spriteX(), (int16_t)spriteY(), (int16_t)spriteW(), (int16_t)spriteH()}; }
static float s_bodyScale = 1.f;   // the pet's drawn size (life stage): the catch zone (play D6), the blanket
static const uint32_t WIDTH_TWEEN_MS = 600;   // a weight change widens / slims the body this smoothly (visible-weight D4)
// The pet as drawn at its life stage: the sprite box shrunk toward the feet by the body scale, and
// widened about the feet x by the body width target (weight, visible-weight D5).
static Rect stagePetBox() {
  const PartSet* ps = activeSpecies().parts;
  const int fx = spriteX() + (ps && ps->boxFeetX >= 0 ? ps->boxFeetX : spriteW() / 2);
  const int fy = spriteY() + (ps && ps->boxFeetY >= 0 ? ps->boxFeetY : spriteH());
  return stageBoxAbout(petBox(), fx, fy, s_bodyScale, pet_view::bodyWidth());
}
#ifdef DEBUG_KEYS
static bool s_dbgMemSolve = false;   // DEBUG_KEYS 'j': solve the memory board (all pairs) on the next loop
static uint32_t s_dbgScrubUntil = 0; // DEBUG_KEYS '%': a synthetic finger scrubs the bath until then (0 = off)
static uint8_t  s_dbgEggTap = 0;     // DEBUG_KEYS ';': synthetic egg presses, 0 off / 1 fast (10 a second) / 2 calm (1 a second)
static uint32_t s_dbgEggTapNext = 0; // the next synthetic egg press
#endif
static uint32_t s_modeIdleAt = 0;    // last touch in Bedtime / a game: the idle timeouts count from here
static bool     s_cdDown = false;       // a touch that started on the pet is down
static bool     s_cdSession = false;    // a rub session is open (down, or lifted inside the bridge)
static void gameStart(Mode m);
static void gameFinish(Mode m);
static uint8_t  s_cdFun0 = 0;           // Fun when the open rub session started (its star reads it, grove-steady-care D2)
static void groveScore(const char* why);   // the grove (grove-and-rooms D12): defined with careStar
static grove::Unlock s_revealBurst = grove::UNLOCK_COUNT;   // a played reveal's burst, waiting for the Grove to show
// The rooms (grove-and-rooms D2, D8): defined with navAllowed() below the egg state.
static void roomsSync();
static bool viewPinned();
static bool navAllowed();   // the one room-change predicate (D2); the shortcuts gate on it too
static void autoRoom(int room, const char* why, bool logSame);
static int s_gameRoom = rooms::GROVE;   // the room a game was started from: it ends there (D8, D4b)
static void holdTouch();        // the touch that opens or closes a covering screen acts on nothing else (safer-choices D3)
static void wardrobeOpen();     // the wardrobe panel (fresh-days-and-wardrobe D8): defined with applyStatus
static void wardrobeClosed();
static void modeExit(Mode m) {   // hide the mode's objects, restore the scene (filled in by groups 3-7)
  if (m == Mode::Wardrobe) wardrobeClosed();
  if (m == Mode::Bath) { bath::stop(); actionbar::setLatched(ui::BTN_CLEAN, false); }
  if (m == Mode::Bedtime) { bedtime::close(); actionbar::setLatched(ui::BTN_BEDTIME, false); }
  if (m == Mode::Catch || m == Mode::Memory) {   // the game shell: bring the care controls and the scenery back (D5)
    gameFinish(m);                               // stop the game, count the play, show the result
    gameshell::show(false);
    ui::setScenery(true);
    actionbar::setVisible(true);
    hud::setVisible(true);
    lastTick = millis();                         // decay resumes from here: nothing is charged retroactively
    // Back to the room it started from (D8), before the next frame; the Grove when the game ended
    // because the pet left for school / grandma's or became an egg (the view stays there).
    autoRoom(viewPinned() ? (int)rooms::GROVE : s_gameRoom, viewPinned() ? "game end, pinned" : "game end", true);
  }
}
static void modeEnter(Mode m) {  // show the mode's objects
  s_modeIdleAt = millis();
  if (m == Mode::Bath) {
    bath::start(millis(), petBox());
    actionbar::setLatched(ui::BTN_CLEAN, true);
    fx::say(&icon_soap, tr(TextId::PlayScrub));
  }
  if (m == Mode::Bedtime) {
    bedtime::open(millis(), stagePetBox());
    actionbar::setLatched(ui::BTN_BEDTIME, true);
  }
  if (m == Mode::Wardrobe) wardrobeOpen();
  if (m == Mode::Catch || m == Mode::Memory) {   // the game shell (D5): the whole screen, the care clock frozen in loop()
    s_gameRoom = rooms::current();               // the room it started from (the Games corner's buttons): it ends there
    Serial.printf("[rooms] game from room %d\n", s_gameRoom);
    // Catch plays on the Grove's sky and ground (D4b): switch there instantly, before its first frame
    // (this runs inside the press, ahead of the next render). Memory covers the whole scene: no switch.
    if (m == Mode::Catch) autoRoom(rooms::GROVE, "catch sky", true);
    s_cdDown = s_cdSession = false;
    hud::setVisible(false);
    actionbar::setVisible(false);
    ui::setScenery(false);
    gameshell::show(true);
    gameStart(m);
    gameshell::raise();                          // the close control stays in front of the game's objects
  }
}
static void setMode(Mode m) {
  if (m == s_mode) return;
  modeExit(s_mode);
  s_mode = m;
  modeEnter(m);
  Serial.printf("[play] mode %u\n", (unsigned)m);
  roomsSync();   // tabs off / on before the next frame (a mode can start inside lv_timer_handler)
}
static void repaintScene() { ui::repaint(); }

// --- day/night cycle ---
static bool     s_timeSynced = false;
static int      s_lastYday   = -1;
static int      s_riseMin    = 6 * 60, s_setMin = 18 * 60;
static SkyPhase s_dayPhase   = PHASE_DAY;
// The ONE care schedule (school/bedtime/birthday/holidays). Compiled defaults from
// include/care_config.h; setup() replaces it with settings::schedule() at boot.
static care::Schedule s_schedule = care::defaultSchedule();

// --- the nightly time check's record and the dark boots (power-saving D8) ---
// RTC_NOINIT: survives esp_restart() (SW_CPU_RESET) and a panic reset, together with time() (spike 1.3);
// an EN reset or a power-up (POWERON) loses both, so the magic is only trusted after another reset.
// Written fresh at every boot: reason cleared, the last sync / last check / clock-retry count carried forward.
struct PowerBootRec {
  uint32_t magic;
  uint32_t reason;         // POWER_REC_TIME_CHECK: the restart was the nightly time check
  int64_t  utcBefore;      // time() just before that restart (a kept clock must not be older)
  int64_t  lastSyncUtc;    // the last real NTP sync on this chip (0 = none): the drift's "over H h", and
                           // the proof that a kept clock was once synced
  int64_t  lastCheckUtc;   // the last nightly check (0 = none): the once-a-night latch (care::timeCheckUtc)
  uint32_t clockRetries;   // clock retries made since power-on (the backoff; 0 again after a real sync)
  uint32_t untouchedMs;    // POWER_REC_CLOCK_RETRY: how long the pet was untouched (the offline nap goes on)
};
static const uint32_t POWER_REC_MAGIC       = 0x50574232;   // "PWB2" (PWB1 had no clock-retry fields)
static const uint32_t POWER_REC_TIME_CHECK  = 1;
static const uint32_t POWER_REC_CRASH       = 2;            // a software restart after an LVGL assert
static const uint32_t POWER_REC_CLOCK_RETRY = 3;            // the clock-unknown retry (a quiet restart to ask NTP again)
RTC_NOINIT_ATTR static PowerBootRec s_powerRec;
static void powerRecMarkCrash() { s_powerRec.reason = POWER_REC_CRASH; }   // (the magic is set at every boot)
enum class DarkBoot : uint8_t { None, TimeCheck, NightReset, ClockRetry };
static bool     s_swCrash     = false;            // this boot follows an LVGL-assert restart (ESP_RST_SW)
static DarkBoot s_darkBoot    = DarkBoot::None;   // this boot starts with the screen dark
static bool     s_recKept     = false;            // the record survived the reset (a software / panic reset)
static int64_t  s_utcBefore   = 0;
static int64_t  s_lastSyncUtc = 0;
static int64_t  s_lastCheckUtc = 0;
static uint32_t s_clockRetries = 0;               // clock retries made since power-on (record)
static bool     s_retryBoot    = false;           // this boot is a clock retry (its dark state may be skipped by POWER_NO_SLEEP)
static uint32_t s_retryUntouchedMs = 0;           // the untouched time carried over the retry restart

// First thing in setup(): read and re-arm the record.
static void takePowerRec() {
  const esp_reset_reason_t rr = esp_reset_reason();
  s_recKept = s_powerRec.magic == POWER_REC_MAGIC && rr != ESP_RST_POWERON;
  if (s_recKept) {
    s_lastSyncUtc  = s_powerRec.lastSyncUtc;
    s_lastCheckUtc = s_powerRec.lastCheckUtc;
    s_clockRetries = s_powerRec.clockRetries;
    if (rr == ESP_RST_SW && s_powerRec.reason == POWER_REC_TIME_CHECK) {
      s_darkBoot  = DarkBoot::TimeCheck;
      s_utcBefore = s_powerRec.utcBefore;
    }
    if (rr == ESP_RST_SW && s_powerRec.reason == POWER_REC_CLOCK_RETRY) {
      s_darkBoot  = DarkBoot::ClockRetry;
      s_retryBoot = true;
      s_retryUntouchedMs = s_powerRec.untouchedMs;
    }
    s_swCrash = rr == ESP_RST_SW && s_powerRec.reason == POWER_REC_CRASH;
  }
  s_powerRec = {POWER_REC_MAGIC, 0, 0, s_lastSyncUtc, s_lastCheckUtc, s_clockRetries, 0};
  Serial.printf("[power] boot: reset reason %d, record %s%s\n", (int)rr, s_recKept ? "kept" : "new",
                s_darkBoot == DarkBoot::TimeCheck ? ", nightly time check"
                : s_darkBoot == DarkBoot::ClockRetry ? ", clock retry" : "");
}

// The stored school, bed and holiday values over the compiled defaults: at boot, and again when the night brought
// new holidays.
static void loadSchedule() {
  s_schedule = settings::schedule();
#ifdef SCHEDULE_FROM_BUILD
  {   // developer only: the -DCARE_* times win over the stored ones (shift the schedule without the portal)
    const care::Schedule d = care::defaultSchedule();
    s_schedule.schoolDays = d.schoolDays;
    for (int w = 0; w < 7; w++) {
      s_schedule.schoolStartMin[w] = d.schoolStartMin[w];
      s_schedule.schoolEndMin[w] = d.schoolEndMin[w];
    }
    s_schedule.bedtimeMin = d.bedtimeMin;
    s_schedule.wakeMin = d.wakeMin;
    Serial.println("[care] SCHEDULE_FROM_BUILD: the build's CARE_* times override the settings");
  }
#endif
}

// The requests of the nightly check (update-notice D1, real-weather D3), one after another while Wi-Fi is on: the
// weather first, because a child sees it, then the school holidays (school-holidays D3). Never on a lit boot, which
// shows a black screen meanwhile. They share ONLINE_MS, so that join (10 s) + NTP (8 s) + these stay under the 60 s of
// the power-saving spec, whatever the servers do: each gets an equal part of what is left.
static constexpr uint32_t ONLINE_MS = 35000;
static void nightlyRequests() {
  bool weatherNow = s_darkBoot == DarkBoot::TimeCheck, holidaysNow = weatherNow, version = weatherNow;
#ifdef WEATHER_FETCH_ANY_BOOT   // developer only: at every boot that synced, to measure them without waiting for the night
  weatherNow = true;
#endif
#ifdef HOLIDAYS_FETCH_ANY_BOOT
  holidaysNow = true;
#endif
#ifdef UPDATE_CHECK_ANY_BOOT
  version = true;
#endif
  int16_t lat10, lon10;
  weatherNow = weatherNow && settings::home(lat10, lon10);
  holidaysNow = holidaysNow && settings::school().country[0];
  const uint32_t t0 = millis();
  const auto share = [t0](int toCome) { const uint32_t used = millis() - t0; return used < ONLINE_MS ? (ONLINE_MS - used) / toCome : 0; };
  if (weatherNow) weather::fetch(share(1 + holidaysNow + version));
  if (holidaysNow && school_holidays::fetch(share(1 + version))) loadSchedule();
  if (version) update_check::fetch(share(1));
}

// One-shot clock set from the stored settings (first-time-setup 4.3): join the
// stored network (8 s cap lit, 10 s on a quiet boot), NTP-sync with the stored POSIX TZ, then drop WiFi —
// the ESP32 RTC keeps time after. Non-fatal; no network or a failure -> the
// clock-unknown rules, never setup mode or an error screen.
// After a software / panic reset the clock kept running (power-saving D8). It is waited out with a real
// NTP answer (sntp sync status: getLocalTime() alone would return at once on the kept clock, before NTP
// replies), the drift against it is logged, and when the sync fails a kept clock that this chip once
// synced (record) and that is not older than the restart counts as known: the nightly check without
// network keeps school and night.
static void syncTime() {
  const setup_rules::SetupValues& v = settings::values();
  const char* tz = settings::posixTz()[0] ? settings::posixTz() : setup_rules::BRUSSELS_TZ;
  setenv("TZ", tz, 1);           // also for a kept clock without a join: local time in the stored zone
  tzset();
  struct timeval kept0;
  gettimeofday(&kept0, nullptr);
  const int64_t mono0 = esp_timer_get_time();
  const bool keptOk = s_recKept && s_lastSyncUtc && kept0.tv_sec >= care::CATCHUP_MIN_VALID_UTC &&
                      kept0.tv_sec >= s_lastSyncUtc && kept0.tv_sec >= s_utcBefore;
  bool synced = false;
  bool join = v.ssid[0] != 0;
  if (!join) Serial.println("[daynight] no network stored: clock unknown");
#ifdef POWER_TEST_NTP_FAIL
  if (join && (s_darkBoot == DarkBoot::TimeCheck || s_darkBoot == DarkBoot::ClockRetry)) {   // developer only: the router-off stand-in
    Serial.println("[daynight] POWER_TEST_NTP_FAIL: join skipped (router-off stand-in)");
    join = false;
  }
#endif
  // A lit boot (power-on) shows a black screen while this runs, so it waits less: Wi-Fi 8 s + NTP 4 s
  // at most (was 10 + 8). A failure is not final: the clock retry asks again later, dark. The quiet
  // boots (nightly check, clock retry) keep the long waits: nobody is looking at them.
  const bool quiet = s_darkBoot == DarkBoot::TimeCheck || s_darkBoot == DarkBoot::ClockRetry;
  const uint32_t joinMs = quiet ? 10000 : 8000, ntpMs = quiet ? 8000 : 4000;
  if (join) {
    Serial.printf("[daynight] connecting to WiFi '%s' (tz %s) ...\n", v.ssid, tz);
    WiFi.persistent(false);        // the driver keeps no copy of the credentials (D15)
    WiFi.mode(WIFI_STA);
    WiFi.begin(v.ssid, v.pass);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < joinMs) delay(100);
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("[daynight] WiFi connected (%s), syncing NTP ...\n",
                    WiFi.localIP().toString().c_str());
      logHeap("wifi connected");
      configTzTime(tz, "pool.ntp.org", "time.nist.gov");
      const uint32_t t1 = millis();
      while (!(synced = sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) && millis() - t1 < ntpMs) delay(20);
      if (synced) nightlyRequests();
    } else {
      Serial.println("[daynight] WiFi connect FAILED");
    }
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
  struct timeval now;
  gettimeofday(&now, nullptr);
  struct tm ti;
  localtime_r(&now.tv_sec, &ti);
  if (synced) {
    s_timeSynced = true;
    Serial.printf("[daynight] time = %04d-%02d-%02d %02d:%02d:%02d local\n",
                  ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday,
                  ti.tm_hour, ti.tm_min, ti.tm_sec);
    if (keptOk) {   // the kept clock vs NTP: (kept0 + elapsed) - now; + = the kept clock ran fast
      const int64_t keptUs = (int64_t)kept0.tv_sec * 1000000LL + kept0.tv_usec + (esp_timer_get_time() - mono0);
      const int64_t nowUs  = (int64_t)now.tv_sec * 1000000LL + now.tv_usec;
      Serial.printf("[power] clock drift %+.1f s over %.1f h\n", (double)(keptUs - nowUs) / 1e6,
                    (double)(now.tv_sec - s_lastSyncUtc) / 3600.0);
    }
    s_lastSyncUtc = now.tv_sec;
    s_powerRec.lastSyncUtc = s_lastSyncUtc;
    s_clockRetries = 0;                           // a real answer: the retry backoff starts over
    s_powerRec.clockRetries = 0;
  } else if (keptOk) {
    s_timeSynced = true;
    Serial.printf("[daynight] time sync failed: keeping the clock (%02d:%02d:%02d local, last sync %.1f h ago)\n",
                  ti.tm_hour, ti.tm_min, ti.tm_sec, (double)(now.tv_sec - s_lastSyncUtc) / 3600.0);
  } else {
    Serial.println("[daynight] time sync failed — staying in daytime");
  }
}

static const char* PHASE_NAME[8] = {
  "NIGHT", "DAWN", "SUNRISE", "MORNING", "DAY", "AFTERNOON", "SUNSET", "DUSK"};

#ifdef DEBUG_KEYS
static int s_dbgNight  = -1;  // DEBUG_KEYS: -1 follow the clock, 0 force day ('D'), 1 force night
static int s_dbgSchool = -1;  // DEBUG_KEYS: -1 follow the clock, 1 force school ('S' toggles 1/0)
static int s_dbgMin    = -1;  // DEBUG_KEYS 'M': -1 the real minute of day, else this one (10:00)
static int s_dbgDate   = -1;  // DEBUG_KEYS 'J': -1 the real date, else an index into DBG_DATES (the last = the birthday)
static const int DBG_DATES[][2] = {{1, 10}, {2, 5}, {4, 10}, {7, 4}, {10, 30}, {12, 24}, {1, 1}};
#endif

// Feed the wall-clock school window to the pet (D5). Without a known clock there
// is no school (D7). DEBUG_KEYS overrides win either way.
static int64_t lifeUtc();   // life clock (UTC 0 = unknown; LIFE_DEMO ignores the calendar), defined with lifeRefreshAll
static int lifeTz();
static bool s_schoolNow = false;   // the world's school window as last fed, before any hatch-day exemption
// One slot's school flag: the world's window, unless that slot's own hatch day exempts it (hatch-and-grow
// D11b: no school for an egg, while naming is pending, or for a baby on day 1).
static bool schoolFor(int slot) {
  if (!s_schoolNow) return false;
  const life::LifeRec& lr = save::lifeRec(slot);
  return !life::schoolExempt(lr, life::currentDay(lr, lifeUtc(), lifeTz()));
}
static void feedSchool(bool synced, uint32_t ymd, int wday, int nowMin) {
  bool school = synced && care::inSchool(s_schedule, ymd, wday, nowMin);
#ifdef DEBUG_KEYS
  if (s_dbgSchool >= 0) school = s_dbgSchool == 1;
#endif
  s_schoolNow = school;   // the exemption is applied after the debug override: an egg is never hidden
  pet.setSchool(schoolFor(activeSpeciesIndex()));
  for (int i = 0; i < speciesCount(); i++)   // every off-screen animal, each with its own exemption (every-animal-alive D3)
    if (s_herd.offScreen(i)) s_herd.setSchool(i, schoolFor(i));
}

// The world's night level as last fed (-1 = never: clock unknown and no debug override). A fresh Pet on
// the swap's egg path gets it as its first, level-only setNight, as `pet` got it at boot.
static int8_t s_nightLevel = -1;
static void setNightAll(bool night) {
  s_nightLevel = night ? 1 : 0;
  pet.setNight(night);
  s_herd.setNight(night);   // a wake edge applies morning appetite to the off-screen animals at once
}

// Feed the configured bedtime..wake window to the pet and the herd (D6). Without a known
// clock there is no night (D7: the offline nap replaces it). DEBUG_KEYS wins.
static void feedNight(bool synced, int nowMin) {
#ifdef DEBUG_KEYS
  if (s_dbgNight >= 0) { setNightAll(s_dbgNight == 1); return; }
#endif
  if (synced) setNightAll(care::inNight(s_schedule, nowMin));
}

// Recompute the phase from the clock; on a change restyle + repaint the scene.
static void updateDayNight(bool force) {
  if (!s_timeSynced) {
    feedSchool(false, 0, 0, 0);
    feedNight(false, 0);
    if (force) { setSkyPhase(PHASE_DAY); setSun(288, 52); }
    return;
  }
  struct tm ti;
  if (!getLocalTime(&ti, 50)) return;
  if (ti.tm_yday != s_lastYday) {            // new day → recompute sun times
    solarTimes(ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday,
               settings::lat(), settings::lon(), tzOffsetMinutes(), s_riseMin, s_setMin);
    s_lastYday = ti.tm_yday;
  }
  // Seasons / special days / birthday (candy-redesign D9): only with a known clock,
  // so an offline boot shows no decoration. Applied when the date changes.
  {
    static int s_decorKey = -1;
    int dm = ti.tm_mon + 1, dd = ti.tm_mday;
#ifdef DEBUG_KEYS
    if (s_dbgDate >= 0) {
      const int n = (int)(sizeof(DBG_DATES) / sizeof(DBG_DATES[0]));
      if (s_dbgDate < n) { dm = DBG_DATES[s_dbgDate][0]; dd = DBG_DATES[s_dbgDate][1]; }
      else { const char* nm; int bm, bd; if (decor::birthdayInfo(bm, bd, nm)) { dm = bm; dd = bd; } }
    }
#endif
    if (dm * 100 + dd != s_decorKey) { s_decorKey = dm * 100 + dd; decor::setDate(dm, dd); }
  }
  int nowMin = ti.tm_hour * 60 + ti.tm_min;
#ifdef DEBUG_KEYS
  if (s_dbgMin >= 0) nowMin = s_dbgMin;   // school/night only; the sky keeps the real time below
#endif

  // The pet's night is the configured bedtime..wake (not the sky's sunset).
  feedNight(true, nowMin);
  feedSchool(true, (uint32_t)(ti.tm_year + 1900) * 10000 + (ti.tm_mon + 1) * 100 + ti.tm_mday, ti.tm_wday, nowMin);

  const int skyMin = ti.tm_hour * 60 + ti.tm_min;
  int cx, cy;
  if (sunPos(skyMin, s_riseMin, s_setMin, cx, cy)) setSun(cx, cy); else setMoon(moon::phase(time(nullptr)));

  const SkyPhase p = skyPhaseFor(skyMin, s_riseMin, s_setMin);
  if (force || p != s_dayPhase) {
    Serial.printf("[daynight] now=%02d:%02d  sunrise=%02d:%02d sunset=%02d:%02d  phase=%s\n",
                  ti.tm_hour, ti.tm_min, s_riseMin / 60, s_riseMin % 60,
                  s_setMin / 60, s_setMin % 60, PHASE_NAME[p]);
    s_dayPhase = p;
    setSkyPhase(p);   // restyles + invalidates the scene
  }
}

// One-line care-state trace ([care]) for serial captures and the DEBUG_KEYS 'i' key.
static const char* PRESENCE_NAME[3] = {"home", "school", "grandma"};
static const char* EMO_NAME[] = {"happy", "hungry", "sad", "excited", "sleepy", "sick", "reading",
                                 "thirsty", "bored", "dirty", "grumpy"};
static void logCare(const char* tag) {
  const CareState c = pet.state();
  Serial.printf("[care] %s H%u T%u F%u C%u poop%u weight%u w%.2f sick%u away%u cares%u zero%um sick%um "
                "night%u tucked%u missed%u at=%s emo=%s\n",
                tag, c.hunger, c.thirst, c.fun, c.hygiene, c.poop, c.weight, (double)pet_view::bodyWidth(), c.sick,
                c.away, c.sickCares,
                c.zeroMin, c.sickMin, pet.night(), c.tucked, c.missedBedtime,
                PRESENCE_NAME[(int)pet.presence()], EMO_NAME[(int)pet.emotion()]);
}

// One [herd] line per hatched animal (every-animal-alive D11): the active one from `pet`, the others
// from the herd. At boot, on an off-screen flag change, after a catch-up and on DEBUG_KEYS 'I'.
static const char* const BADGE_NAME[] = {"none", "house", "moon", "food", "drink", "play", "clean", "medicine"};
static void logHerdPet(const char* tag, int slot, const Pet& p, bool active) {
  const CareState c = p.state();
  Serial.printf("[herd] %s %d %s%s H%u T%u F%u C%u poop%u sick%u away%u tucked%u missed%u grumpy%lus at=%s badge=%s\n",
                tag, slot, speciesAt(slot).name, active ? " (active)" : "", c.hunger, c.thirst, c.fun, c.hygiene,
                c.poop, c.sick, c.away, c.tucked, c.missedBedtime, (unsigned long)(p.grumpyLeftMs() / 1000),
                PRESENCE_NAME[(int)p.presence()], BADGE_NAME[(int)herd::badge(p, true, pet.night())]);
}
static void logHerd(const char* tag) {
  const int active = activeSpeciesIndex();
  for (int i = 0; i < speciesCount(); i++) {
    if (i == active) {
      if (save::lifeRec(i).kind == (uint8_t)life::Kind::Hatched) logHerdPet(tag, i, pet, true);
    } else if (s_herd.offScreen(i)) {
      logHerdPet(tag, i, s_herd.at(i), false);
    }
  }
}

// The emotion the pet SHOWS: its own, or (DEBUG_KEYS 'e') a forced one to check
// every expression on the board. Care logic always uses pet.emotion().
#ifdef DEBUG_KEYS
static int s_dbgEmotion = -1;   // -1 = the pet's own; 'e' cycles 0..Grumpy, then back to -1
static bool s_dbgAway = false;  // 'a': hide the pet as if away (pet_view::setVisible)
#endif
// rub / tap state (the cuddle block further down: onPetEdge)
static play::TravelMeter s_cuddle;
static int      s_cdBeats = 0;          // awake beats this session (a sleeping pet's hearts do not count)
static uint32_t s_cdRelMs = 0;
static int      s_cdRelX = 0, s_cdRelY = 0;

static uint32_t s_happyUntil = 0;       // a cuddle lifts the mood to Happy until then (millis; 0 = off)
// power-saving D3: Dozing/Dimmed/Dark stage on a shown pet. It shows nothing: the pet keeps its real
// mood (only real sleep looks asleep); it only joins petAsleep(). Pet is never told.
static bool s_dozing = false;
static Emotion shownEmotion() {
#ifdef DEBUG_KEYS
  if (s_dbgEmotion >= 0) return (Emotion)s_dbgEmotion;
#endif
  // A cuddle lifts the mood to Happy for a moment (play-and-games 2.2), unless something bigger shows.
  if (s_happyUntil) {
    const Emotion e = pet.emotion();
    if (e != Emotion::Sick && e != Emotion::Sleepy && e != Emotion::Reading && e != Emotion::Excited) return Emotion::Happy;
    return e;
  }
  return pet.emotion();
}

// Boot catch-up (D8): every hatched animal lives through the time it was off (every-animal-alive D7),
// weighted by night/school and capped (care::catchUpWorldMs), then floored (Pet::catchUp). The active
// pet is skipped while it is an egg (its needs are frozen) or at grandma's; the herd skips grandma's
// itself. Persisted at once (fresh last-seen), so a quick reset can't re-apply the gap. Every write here
// stamps a fresh last-seen over every block, so the herd is caught up before the one write at the end.
static uint32_t s_nappedUntil = 0;   // millis() until which "I napped..." shows (0 = off)
static void runCatchUp(int64_t lastSeenUtc, const char* tag) {
  if (!s_timeSynced) {   // no catch-up for anyone
    Serial.printf("[care] catch-up %s: skipped (clock unknown)\n", tag);
    if (save::lastSeen() != 0) save::writeNow(pet);   // forget a stale last-seen now (no double-count later)
    return;
  }
  const int64_t nowUtc = (int64_t)time(nullptr);
  const uint32_t worldMs = care::catchUpWorldMs(s_schedule, lastSeenUtc, nowUtc, tzOffsetMinutes());
  const bool valid = lastSeenUtc >= care::CATCHUP_MIN_VALID_UTC && lastSeenUtc < nowUtc;
  const int64_t gapS = valid ? nowUtc - lastSeenUtc : 0;
  // Morning appetite (need-pacing D3): the time off spanned a wake time, so every hatched animal woke
  // hungry and thirsty. After the catch-up, before the save (a no-op at grandma's).
  const bool woke = care::wakeBetween(s_schedule, lastSeenUtc, nowUtc, tzOffsetMinutes());

  // The off-screen animals (the herd skips grandma's and everything that is not live).
  s_herd.catchUp(worldMs);
  if (woke) s_herd.morningAppetite();

  // The active pet: "I napped" stays its own.
  if (save::lifeRec(activeSpeciesIndex()).kind != (uint8_t)life::Kind::Hatched) {
    Serial.printf("[care] catch-up %s: skipped for the active animal (still an egg: needs are frozen)\n", tag);
  } else if (pet.presence() == Presence::Grandma) {
    Serial.printf("[care] catch-up %s: skipped (at grandma's)\n", tag);
  } else {
    pet.catchUp(worldMs);
    Serial.printf("[care] catch-up %s: last-seen %lld gap %llds -> world %lus\n", tag, (long long)lastSeenUtc,
                  (long long)gapS, (unsigned long)(worldMs / 1000));
    if (gapS * 1000 >= (int64_t)care::CATCHUP_MSG_MIN_MS) {
      s_nappedUntil = millis() + care::CATCHUP_MSG_SHOW_MS;
      if (s_nappedUntil == 0) s_nappedUntil = 1;
      Serial.println("[care] napped message");
    }
    logCare("caught up");
    if (woke) {
      pet.morningAppetite();
      logCare("morning appetite (boot)");
    }
  }
  logHerd("caught up");
  save::writeNow(pet);
}

// Life (hatch-and-grow D3/D5): recompute every hatched animal's stage from the clock
// (UTC epoch 0 = clock unknown -> the powered-on-minutes fallback). Raising a stage
// leaves a party pending (stage > celebrated); stages never go backwards.
// LIFE_DEMO (4.2): a day lasts 3 minutes. The calendar is ignored (UTC 0 = clock unknown), so
// the powered-on-minutes fallback runs the days; each real minute counts as 480 awake minutes.
#ifdef LIFE_DEMO
static const int LIFE_DEMO_MIN_PER_MIN = 1440 / 3;
static int64_t lifeUtc() { return 0; }
#else
static int64_t lifeUtc() { return s_timeSynced ? (int64_t)time(nullptr) : 0; }
#endif
static int lifeTz() { return lifeUtc() ? tzOffsetMinutes() : 0; }
static void updateAgeSlot();   // the top bar's age text (group 5)

// Stage care (hatch-and-grow D13): each animal's need rate follows its real stage: the ACTIVE one and
// every off-screen hatched one (every-animal-alive D3). Called at boot (before the catch-up), on a swap,
// after a stage rise and at hatch. An egg / unstarted animal is x1.
static uint16_t needRateFor(int slot) {
  const life::LifeRec& r = save::lifeRec(slot);
  return r.kind == (uint8_t)life::Kind::Hatched ? life::needRateQ8((life::Stage)r.stage) : 256;
}
static void applyNeedRate() {
  const uint16_t q8 = needRateFor(activeSpeciesIndex());
  if (pet.stageRateQ8() != q8) Serial.printf("[life] need rate x%u/256\n", (unsigned)q8);
  pet.setStageRateQ8(q8);
  for (int i = 0; i < speciesCount(); i++)
    if (s_herd.offScreen(i)) s_herd.setRate(i, needRateFor(i));
}

static void lifeRefreshAll(const char* tag) {
  const int64_t nowUtc = lifeUtc();
  const int tz = lifeTz();
  for (int i = 0; i < speciesCount(); i++) {
    life::LifeRec& r = save::lifeRec(i);
    if (r.kind != (uint8_t)life::Kind::Hatched) continue;
    const uint8_t was = r.stage;
    const uint32_t epoch = r.hatchEpoch;
    life::refresh(r, nowUtc, tz);
    if (r.stage != was || r.hatchEpoch != epoch) save::markLifeDirty();   // a stage rose, or the clock was adopted
    if (r.stage != was)
      Serial.printf("[life] stage %s %s: %u -> %u (day %lu, party %s)\n", tag, speciesAt(i).name, was, r.stage,
                    (unsigned long)life::currentDay(r, nowUtc, tz), life::partyPending(r) ? "pending" : "no");
  }
  applyNeedRate();   // a stage may have risen for the active animal
}

// Once a minute: every hatched animal's powered-on minutes (the no-clock fallback), then the stage.
// `minutes` = whole minutes since the last count: 1 on a lit screen, the whole gap after a dark sleep
// (power-saving D7: the device is powered on while dark, so dark minutes count), 0 = only refresh
// the stage and the age (every dark wake pass, so a relit screen shows them current).
static void lifeMinuteTick(uint32_t minutes) {
#ifdef LIFE_DEMO
  minutes *= LIFE_DEMO_MIN_PER_MIN;
#endif
  for (int i = 0; minutes && i < speciesCount(); i++) {
    life::LifeRec& r = save::lifeRec(i);
    if (r.kind == (uint8_t)life::Kind::Hatched) {
      for (uint32_t k = 0; k < minutes && r.awakeMin < 0xFFFF; k++) life::tickAwake(r);   // saturating
      save::markLifeDirty();
    }
  }
  lifeRefreshAll("minute");
  updateAgeSlot();
}

static void startEat(uint32_t now, int kind) {
  eat.kind = kind;
  const Emotion e = shownEmotion();     // Excited after feed/drink
  if (e != engine.emotion()) updateGiraffe(e);
  eat.active = true;
  eat.start = now;
}

// Sleep + thought-bubble STATE + scheduling (the objects live in anim/engine).
SleepAnim slp;
static void startSleep(uint32_t now) { slp.active = true; slp.start = now; Serial.println("[sleep] start"); }
static void stopSleep() { slp.active = false; Serial.println("[sleep] stop"); }

// The thought bubble (books-tricks-wishes D8): a wish while a need is below 40, else a daydream while Happy.
static const uint32_t BUBBLE_ON_MS = 3800;     // each bubble shows this long
static const uint32_t WISH_GAP_MS  = 12000;    // quiet gap after a bubble before the next wish
static const uint32_t DREAM_GAP_MS = 20000;    // ... before the next daydream
BubbleAnim s_bubble;

// Play animations rotate through a list on each quick play press. Butterfly & bubbles
// are universal; the KITE and KICK are SIGNATURE CAPABILITY HOOKS (AD-12/FR6) —
// they only run when the active descriptor declares CAP_KITE / CAP_KICK. Quick play's
// rotation never kicks (grove-and-rooms D3): the kick waits for the grove's ball (D11).
enum PlayKind { PLAY_BUTTERFLY, PLAY_BUBBLES, PLAY_KITE, PLAY_KICK, PLAY_KINDS };
static const uint32_t PLAY_MS[PLAY_KINDS] = {2200, 2400, 2600, 2400};

static bool playKindSupported(int kind) {
  if (kind == PLAY_KITE) return activeSpecies().caps & CAP_KITE;
  if (kind == PLAY_KICK) return activeSpecies().caps & CAP_KICK;
  return true;   // butterfly, bubbles — universal
}

static void reloadBall();
struct PlayAnim {
  bool active = false;
  uint32_t start = 0;
  int kind = 0;
  int nbx = -999, nby = -999;      // this frame's kick-ball centre
};
PlayAnim play_;
static int s_playKind = 0;         // advances each press so play varies
static int s_kickPose = -1;        // which pose is in the pose buffer (-1 none, 0 normal, 1 kick1, 2 kick2)

// forced < 0: the next kind in quick play's rotation (supported, never the kick); else exactly that kind.
static void startPlay(uint32_t now, int forced = -1) {
  if (pet_view::visiting()) pet_view::cancelVisit();   // a play takes the pet (kick > visit); visitTick logs the end
  int k = forced;
  if (k < 0) {
    k = s_playKind;
    for (int i = 0; i < PLAY_KINDS && (k == PLAY_KICK || !playKindSupported(k)); i++) k = (k + 1) % PLAY_KINDS;
    s_playKind = (k + 1) % PLAY_KINDS;
  }
  play_.kind  = k;
  play_.active = true;
  play_.start  = now;
  play_.nbx = play_.nby = -999;
  s_kickPose = -1;
  if (k == PLAY_KICK) reloadBall();   // the active species' ball into the RAM buffer
}

static void tickPlay(uint32_t now) {                  // expiry
  if (now - play_.start >= PLAY_MS[play_.kind]) play_.active = false;
}

// Kite: swoops side-to-side in the open upper-left sky at a fixed height (y32),
// clear of the meters above and the clouds below. A custom-draw object.
static const int KITE_Y = 32;
static lv_obj_t* s_kite = nullptr;
static int s_kiteTail = 0;
static void kiteDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a; lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  drawKite(dc, a.x1 + 7, a.y1 + 6, s_kiteTail);
}
static void showKite(bool on, uint32_t t) {
  if (on) {
    const int x = 56 + (int)(20.0f * sinf(t / 360.0f));     // swoop x 36..76
    lv_obj_set_pos(s_kite, x - 7, KITE_Y - 6);
    const int tail = (int)(t / 200);
    if ((tail & 1) != (s_kiteTail & 1)) lv_obj_invalidate(s_kite);
    s_kiteTail = tail;
  }
  draw::show(s_kite, on);
}

// Kick (play kind #4): a beach ball rolls in from the right and the pet volleys
// it up-and-right. The kick poses go through the pose writer (the kick "owns" the
// pet while active); the ball is one rotating lv_image in front of everything.
static const int      KICK_BALL_R    = BALL_PX / 2;
static const int      KICK_CONTACT_X = 195;            // ball rest x (at the kicking foot)
static const int      KICK_REST_Y    = 150;            // ball center on the ground (190 - r)
static const uint32_t KICK_ROLL_END  = 600;            // ball has rolled in by here
static const uint32_t KICK_LAUNCH    = 1150;           // leg extends / ball launches

static void setKickPose(int pose) {
  if (pose == s_kickPose) return;
  pet_view::showSpecial(pose == 2 ? pet_view::Special::Kick2
                        : pose == 1 ? pet_view::Special::Kick1 : pet_view::Special::None,
                        shownEmotion());
  s_kickPose = pose;
}

static int kickPose(uint32_t t) {
  if (t < KICK_LAUNCH - 150) return 0;   // roll-in + the delay (normal pose)
  if (t < KICK_LAUNCH)       return 1;   // windup cock
  if (t < KICK_LAUNCH + 200) return 2;   // extend (ball launches at KICK_LAUNCH)
  if (t < KICK_LAUNCH + 400) return 1;   // recover
  return 0;                              // settle (ball flying off)
}

static void kickBallPos(uint32_t t, uint32_t T, int& bx, int& by) {
  if (t < KICK_ROLL_END) {                               // roll in along the ground
    const float p = (float)t / KICK_ROLL_END;
    bx = 305 + (int)((KICK_CONTACT_X - 305) * p);
    by = KICK_REST_Y;
  } else if (t < KICK_LAUNCH) {                           // rest at the foot
    bx = KICK_CONTACT_X; by = KICK_REST_Y;
  } else {                                                // volleyed up-and-right
    const float tt = (float)(t - KICK_LAUNCH) / (T - KICK_LAUNCH);
    bx = KICK_CONTACT_X + (int)(155.0f * tt);
    by = KICK_REST_Y - (int)(230.0f * tt) + (int)(120.0f * tt * tt);
  }
}

// Ball spins with horizontal travel so it looks like it's rolling.
static int kickBallAngle(int bx) { return (bx - 305) * 3; }

static void showBall(bool on) {
  on = on && s_ballOk && play_.nbx > -900;
  if (on) {
    lv_obj_set_pos(s_ballImg, play_.nbx - KICK_BALL_R, play_.nby - KICK_BALL_R);
    lv_image_set_rotation(s_ballImg, kickBallAngle(play_.nbx) * 10);   // 0.1° units
    pet_view::lookAt(play_.nbx, play_.nby, pet_view::LOOK_PROP);       // rig: eyes on the ball
  }
  draw::show(s_ballImg, on);
}

// Kick tick: expiry, the kick pose (sole pose writer while kicking), ball position.
static void tickKick(uint32_t now) {
  const uint32_t t = now - play_.start, T = PLAY_MS[PLAY_KICK];
  if (t >= T) {                              // done: restore the pet
    play_.active = false;
    play_.nbx = play_.nby = -999;
    s_kickPose = -1;
    updateGiraffe(shownEmotion());
    return;
  }
  setKickPose(kickPose(t));
  kickBallPos(t, T, play_.nbx, play_.nby);
}

// The pet's head for the speech bubble + particles (design D7): the rig's live
// head anchor, or the descriptor's "by the head" point (halfW 0) for a sprite animal.
static bool headForFx(int& x, int& y, int& halfW) {
  if (petHeadAnchor(x, y, halfW)) return true;
  const SpeciesAnchors& a = activeSpecies().anchors;
  x = a.sleepX0; y = a.sleepY0; halfW = 0;
  return pet_view::visible();
}

// Clean animation: sparkles twinkle over each poop slot as it is swept away
// (fx twinkles, fired by rewardFor); this only keeps the timing + the rig's gaze.
static const uint32_t CLEAN_MS = 600;
struct CleanAnim { bool active = false; uint32_t start = 0; uint8_t n = 0; };
CleanAnim cln;

static void startClean(uint32_t now, uint8_t n) { cln.active = true; cln.start = now; cln.n = n; }

static void tickClean(uint32_t now) {
  if (now - cln.start >= CLEAN_MS) cln.active = false;
  if (cln.active && cln.n) pet_view::lookAt(ui::POOP_X[0], ui::POOP_Y[0], pet_view::LOOK_PROP);   // rig: watch the sweep
}

// The care reward (design D8): FEED/DRINK burst hearts at the mouth, PLAY bursts
// stars above the head, CLEAN twinkles over each swept poop (n = how many). Called
// from onButton and from the DEBUG_KEYS care keys, which bypass it.
enum class Reward : uint8_t { Feed, Drink, Play, Clean };
static void rewardFor(Reward r, uint8_t poops = 0) {
  switch (r) {
    case Reward::Feed:
    case Reward::Drink: {
      const SpeciesAnchors a = pet_view::anchors();
      fx::burst(fx::Particle::Heart, a.mouthX, a.mouthY - 6, 4, 36);
      break;
    }
    case Reward::Play: {
      int hx, hy, hw;
      headForFx(hx, hy, hw);
      fx::burst(fx::Particle::Star, hx, hy + 12, 4, 60);
      break;
    }
    case Reward::Clean:
      for (uint8_t i = 0; i < poops && i < Pet::MAX_POOP; i++)
        fx::burst(fx::Particle::Spark, ui::POOP_X[i], ui::POOP_Y[i], poops > 2 ? 1 : 2, 16);
      break;
  }
}

// A full tummy or a quenched pet refuses (need-pacing D2). EVERY feeding path (FEED, DRINK, the snack
// context button, debug keys f/x/d) asks this FIRST, before wakeFromStageNap, careNote, the eat/drink
// animation and the reward, so a refusal starts nothing: the pet only says so, and Pet changed nothing.
// Away is not a refusal (the action is a no-op there and says nothing).
enum class Refuse : uint8_t { Meal, Snack, Drink };
static bool refused(Refuse what) {
  if (pet.presence() != Presence::Home) return false;
  const bool drink = what == Refuse::Drink;
  if (!(drink ? pet.refusesDrink() : what == Refuse::Snack ? pet.refusesSnack() : pet.refusesFood())) return false;
  fx::say(drink ? &icon_need_thirst_16 : &icon_need_hunger_16, tr(drink ? TextId::SayNotThirsty : TextId::SayFull));
  logCare(what == Refuse::Meal ? "refused meal" : what == Refuse::Snack ? "refused snack" : "refused drink");
  return true;
}

// --- backlight + idle chain (power-saving D2-D4, D9) ---
// power::Idle (core) decides the stage; main applies it: doze = s_dozing (no look), dim = backlight 28 +
// LVGL refresh 200 ms + loop delay 20 ms. Every backlight write logs "[power] backlight N".
static const uint8_t  BL_FULL      = 255;
static const uint8_t  BL_DIM       = 28;       // ~11% — visibly dim, not off
static const uint32_t REFR_FULL_MS = 33, REFR_DIM_MS = 200;
static const uint32_t LOOP_FULL_MS = 5,  LOOP_DIM_MS = 20;
// (the build flag is POWER_NO_SLEEP, not NO_SLEEP: ESP-IDF's rtc.h has an enum constant NO_SLEEP, so -DNO_SLEEP breaks the build)
#ifdef POWER_NO_SLEEP
static const bool kNoSleep = true;             // developer build: the chain stops at Dimmed
#else
static const bool kNoSleep = false;            // Dark = panel asleep + ESP32 light sleep (D5)
#endif
static uint32_t s_lastInteract = 0;           // the clock-unknown nap (NAP_AFTER_MS) counts from here
static power::Idle s_idle;
static bool     s_dimmed       = false;       // the dim stage is applied (backlight, refresh rate, loop delay)
static uint32_t s_loopDelay    = LOOP_FULL_MS;
static bool     s_nameHeld     = false;       // a new pet's naming keypad was closed by the idle chain: reopen on activity

static bool     s_lightsOutPending = false;   // dim once the BED tap's finger lifts
static bool     s_dark         = false;       // Dark is applied: panel asleep, backlight 0; loop() light-sleeps at its top
static bool     s_swallowTouch = false;       // the tap that woke a dark screen: LVGL sees RELEASED until a raw release (D6)
static bool     s_touchDown    = false;       // the finger, as touchRead last saw it (never while a touch is swallowed or held back)
static int      s_tx = 0, s_ty = 0;           // ... and where
static bool     s_holdTouch    = false;       // the same for a touch that opened or closed a covering screen (safer-choices D3); its own
                                              // flag, because s_swallowTouch also means "the waking tap" to the dream and the reveal
// The dark stop: the empty stop (battery-awareness D6) and a short BOOT press (setup-deep-sleep D6).
// s_battEmpty follows the Monitor (readBattery): set at Empty, cleared when the level is anything else
// (Unknown included: no cell, no stop). While it is set, only the charge-me screen lights the panel. The lit
// stop runs at two loop tops (powerDarkPoint): Close (cancel what is open; that pass's lv_timer_handler runs
// the async deletes), then Dark (save, charge-me only for Empty and unless night, dark). Empty wins over Boot.
enum class DarkStop : uint8_t { None, Close, Dark };
enum class DarkWhy : uint8_t { Empty, Boot };
static bool     s_battEmpty    = false;
static DarkStop s_darkStop     = DarkStop::None;
static DarkWhy  s_darkStopWhy  = DarkWhy::Empty;
static bool     s_chargeMeDue  = false;       // show the charge-me screen at the next loop top (dark point)
static bool     s_gameNoResult = false;       // gameFinish: the dark stop closes the game, nothing is counted

// The ONE backlight writer (D8): logs every write, so "no flash at boot" and "never lit at night"
// are checkable on the serial log. Lit only after a fresh frame (setup() end, leaveDark()).
static void backlight(uint8_t level) {
  Serial.printf("[power] backlight %u\n", (unsigned)level);
  ledcWrite(TFT_BL, level);                   // core 3+: ledc is pin-addressed
}
static void powerStep();                      // defined with the other power code, before touchRead
static void powerApply(power::Result r);
// Lights out at tuck-in (D6): the idle machine jumps to Dimmed (and goes dark after LIGHTS_OUT_DARK_MS in
// group 4); the next touch re-brightens via powerActivity().
static void lightsOut() {
  s_lightsOutPending = false;
  s_idle.lightsOut(millis());
  powerStep();
  Serial.println("[care] lights out");
}

// --- clock-unknown fallback (D7): nap after NAP_AFTER_MS untouched, wake on touch ---
#ifdef DEBUG_OFFLINE
static const uint32_t NAP_AFTER_MS = 20000;               // dev build: nap quickly to verify the fallback
#else
static const uint32_t NAP_AFTER_MS = care::NO_CLOCK_NAP_MS;
#endif

// --- runtime species swap (AD-13) ---
static int s_pendingSwap = -1;   // latched swap request (registry index); applied atop loop()
static int s_beforeEgg = -1;     // the hatched animal that was on screen before this egg: the egg's back arrow goes there (safer-choices D5; RAM only)

// Copy the ACTIVE species' const ball into the fixed RAM buffer. No ball art
// (or one that doesn't fit) -> no ball; the kick still plays.
static void reloadBall() {
  const lv_image_dsc_t* b = static_cast<const lv_image_dsc_t*>(activeSpecies().ball);
  s_ballOk = s_ballBuf && b && b->data && b->data_size <= BALL_BYTES;
  if (s_ballOk) {
    lv_image_cache_drop(&s_ballDsc);   // the buffer is rewritten: drop LVGL's cache, re-set the src
    memcpy(s_ballBuf, b->data, b->data_size);
    s_ballDsc = *b;
    s_ballDsc.data = s_ballBuf;
    lv_image_set_src(s_ballImg, &s_ballDsc);
  }
  Serial.printf("[ball] %s: %s\n", activeSpecies().name, s_ballOk ? "ok" : "none");
}

// --- the egg (hatch-and-grow D6) ---
// While the active animal is an Egg the egg screen replaces the pet, the controls and the
// meters; needs are frozen (pet.update is skipped in loop()) and the catch-up is skipped.
static bool     s_eggOn = false;        // the egg screen is up
static uint8_t  s_eggTaps = 0;          // presses since the last eggStep
static uint32_t s_eggRem = 0;           // eggStep's tap-rate credit (runtime only)
static uint32_t s_eggLast = 0;          // last eggStep time
static uint8_t  s_eggSavedW = 0;        // warmth at the last "dirty" mark
static const uint32_t EGG_STEP_MS = 250;   // eggStep cadence; eggStep itself counts at most one tap per EGG_TAP_GAP_MS

static life::LifeRec& activeLife() { return save::lifeRec(activeSpeciesIndex()); }
static life::WardrobeRec& activeWardrobe() { return wardrobe_save::rec(activeSpeciesIndex()); }
// The piece the active animal wears (fresh-days-and-wardrobe D2): its choice, else its newest gift.
static life::Piece activeWornPiece() { return life::wornPiece(activeLife().gifts, activeWardrobe()); }

// Style from care (D10): one counter per care kind, capped per hour (mash-proof). Runtime-only caps,
// one per species slot. Counts only for a hatched baby/kid/teen (life::noteCare checks).
// Games (play-and-games 6-7): call careNote(life::CareKind::Play) when a round counted.
static const int CARE_SLOTS = herd::MAX_SLOTS;
static_assert(CARE_SLOTS == herd::MAX_SLOTS, "one per-animal slot count (herd::MAX_SLOTS)");
static life::CareCap s_careCap[CARE_SLOTS];
// The grove's star pacing (grove-steady-care D3): one star per kind of care an hour, one per slot like
// s_careCap (a swap keeps it, a restart starts the hour over). Used by careStar.
static grove::Pacing s_pacing[CARE_SLOTS];
// Care button rests (need-pacing D4): a TAKEN meal rests FEED, a taken drink rests DRINK. The snack
// never rests (only a completely full tummy refuses it). Never started by a refusal, an away no-op or the debug
// keys (they stay ungated, for testing). Runtime only, not saved: a restart clears them. Started
// with onButton's fresh millis(), which is never ahead of the next loop pass's `now`.
// One pair per species slot like s_pacing (every-animal-alive D8): a rest belongs to the animal that was fed
// and keeps running on the millis() clock while that animal is off screen. restFor() picks the shown one's.
static Rest s_feedRest[CARE_SLOTS], s_drinkRest[CARE_SLOTS];
static void carePresent(int slot, life::Piece p);   // the present's show, with today's idea reaction (below)
// The same care, once grown up, counts toward the other styles' accessories (fresh-days-and-wardrobe D10):
// life::notePractice on the same CareCap (noteCare refuses a grown-up before it takes a point). Each counted
// one is saved; an accessory earned goes on (`worn` = it) and its present shows once the pet is free.
static void carePractice(int i, life::CareKind k) {
  life::WardrobeRec& w = wardrobe_save::rec(i);
  const life::WardrobeRec before = w;
  const life::LifeRec& lr = save::lifeRec(i);
  life::notePractice(w, s_careCap[i], lr, k, millis());
  if (memcmp(&before, &w, sizeof(w)) == 0) return;              // not grown up, its own style, capped or full
  const life::Piece given = life::newestGiven(lr.gifts, lr.gifts, before, w);
  if (given != life::Piece::None) w.worn = (uint8_t)given;
  wardrobe_save::commit();
  Serial.printf("[wardrobe] practice %u -> tiara %u sweatband %u nightcap %u chef %u%s\n", (unsigned)k, w.styleCount[0],
                w.styleCount[1], w.styleCount[2], w.styleCount[3], given != life::Piece::None ? ", a present" : "");
  if (given == life::Piece::None) return;
  wardrobe_save::log(i, lr.gifts, "care present");
  carePresent(i, given);
}
static void careNote(life::CareKind k) {
  const int i = activeSpeciesIndex();
  if (i < 0 || i >= CARE_SLOTS || s_eggOn) return;
  if (life::noteCare(save::lifeRec(i), s_careCap[i], k, millis())) {
    save::markLifeDirty();
    const life::LifeRec& r = save::lifeRec(i);
    Serial.printf("[life] care %u -> sparkly %u sporty %u sleepy %u foodie %u\n", (unsigned)k, r.counters[0], r.counters[1],
                  r.counters[2], r.counters[3]);
  }
  carePractice(i, k);
}

// Babies nap (D13): awake time counts only while the pet is up at home in the daytime; any touch or care
// action resets it and ends a nap. LIFE_DEMO shortens both periods 30x (a demo day is 3 min).
#ifdef LIFE_DEMO
static const uint32_t NAP_SCALE_DIV = 30;
#else
static const uint32_t NAP_SCALE_DIV = 1;
#endif
static uint32_t s_napAwakeMs = 0;   // awake ms toward the next nap
static uint32_t s_napEndMs   = 0;   // millis() when the running stage nap ends (0 = none)
static void wakeFromStageNap(const char* why) {
  s_napAwakeMs = 0;
  if (pet.stageNapping()) { pet.setStageNap(false); s_napEndMs = 0; Serial.printf("[life] nap over (%s)\n", why); }
}

// The favourite idle flourish of a grown-up (D10), and a teen's hint at the style it is heading for
// (style-reveal D3): life::flourishStyle / flourishEveryMin. s_dbgStyle (debug key 'r') overrides the style.
static int s_dbgStyle = -1;
static uint32_t s_nextFlourish = 0;
#ifdef LIFE_DEMO
static const uint32_t FLOURISH_DIV = 8;   // grown-up every 30 s, teen every 60 s
#else
static const uint32_t FLOURISH_DIV = 1;
#endif
static uint32_t flourishEveryMs(const life::LifeRec& r) {
  uint32_t min = life::flourishEveryMin((life::Stage)r.stage);
  if (min == 0) min = life::flourishEveryMin(life::Stage::Grown);   // only the debug override flourishes here
  return min * 60000u / FLOURISH_DIV;
}

// The top bar's name slot: the child's given name once the pet is named, else the species' default.
static void refreshHudName() {
  const life::LifeRec& r = activeLife();
  hud::setName(life::named(r) ? r.name : activeSpecies().displayName);
}

// --- the naming keypad (hatch-and-grow D12) ---
// Opens for a hatched animal that has no name yet: ~2.3 s after hatching (the hatch banner plays on the
// baby first), at boot and after a swap (a power cut while naming, or a first-time pick). It is modal,
// like the picker: the scene is hidden and loop() returns early. It reopens until the name is saved.
static uint32_t s_nameAt = 0;                    // 0 = nothing pending; else the time the keypad may open
static const uint32_t NAME_AFTER_HATCH_MS = 2300, NAME_AFTER_BOOT_MS = 600;

static void scheduleNaming(uint32_t now, uint32_t delayMs) {
  const life::LifeRec& r = activeLife();
  if (r.kind != (uint8_t)life::Kind::Hatched || life::named(r)) return;
  s_nameAt = now + delayMs;
  if (!s_nameAt) s_nameAt = 1;
}

static void closeNaming() {                      // back to the home screen; this touch does nothing there
  namepad::close();
  draw::show(ui::sceneRoot(), true);
  ui::repaint();
  holdTouch();
}

static void onNamed(const char* name) {          // yes to "Heet ik ...?": a new pet's name, or a new name (nothing else changes)
  life::LifeRec& r = activeLife();
  life::setName(r, name);
  save::markLifeDirty();
  save::writeLifeNow();
  refreshHudName();
  closeNaming();
  Serial.printf("[life] named %s: %s\n", activeSpecies().name, r.name);
  logHeap("naming closed");
}

static void openNaming() {
  s_nameAt = 0;
  draw::show(ui::sceneRoot(), false);            // the scene is hidden while the keypad covers it
  namepad::open(activeSpecies().displayName, onNamed);   // pre-filled with the animal's default name
  holdTouch();
  logHeap("naming open");
}

// --- renaming (safer-choices D7) ---
// A 3 s hold on the name in the top bar, read from the raw touch in loop(): the same keypad with the current
// name and a back arrow. Closed by itself (powerCancelModals) it stays closed: the pet has a name.
static tap::HoldTracker s_renameHold;
static void onRenameCancel() {
  closeNaming();
  Serial.printf("[life] rename cancelled: still %s\n", activeLife().name);
  logHeap("naming closed");
}
static void openRename() {
  Serial.printf("[life] rename %s: %s\n", activeSpecies().name, activeLife().name);
  draw::show(ui::sceneRoot(), false);
  namepad::open(activeLife().name, onNamed, onRenameCancel);
  holdTouch();
  logHeap("naming open");
}

// The rig's proportions for the active animal's CELEBRATED stage (the party tweens to the
// real stage later); an egg / unstarted animal is drawn at 1.0 (and hidden anyway).
static void applyStageProfile(uint32_t now) {
  const life::LifeRec& r = activeLife();
  const life::StageProfile p = life::stageProfile(r.kind == (uint8_t)life::Kind::Hatched ? (life::Stage)r.celebrated
                                                                                        : life::Stage::Egg);
  s_bodyScale = p.body;
  pet_view::setBodyWidth(care::bodyWidth(pet.weight()), 0, now);   // this animal's own width, at once
  pet_view::setProportions(p.body, p.head, p.eyeBoost, 0, now);    // (keeps the width just set)
  gift::wear(r.kind == (uint8_t)life::Kind::Hatched ? activeWornPiece() : life::Piece::None, now, false);
  updateAgeSlot();
}

// The top bar's age slot: "dag N" for a hatched animal, empty for an egg. No stage word: next to
// the name it does not fit the bar ("volwassen - dag 12" was clipped); the stage shows in its size.
static void updateAgeSlot() {
  const life::LifeRec& r = activeLife();
  if (r.kind != (uint8_t)life::Kind::Hatched) { hud::setAge(""); return; }
  char buf[24];
  snprintf(buf, sizeof(buf), tr(TextId::AgeFmt), (unsigned long)life::currentDay(r, lifeUtc(), lifeTz()));
  hud::setAge(buf);
}

// --- the growing-up party (hatch-and-grow D7) ---
// Gate: stage > celebrated, home, awake, nothing else going on, and a touch. Until it plays the
// rig stays at the celebrated stage's size (needs already follow the real stage). Sequence from
// the loop clock: confetti + banner, then the 600 ms size tween, then the gift pops on and the
// record is committed (celebrated = stage, gift bits for every skipped stage, saved). A power cut
// before the commit replays the whole party after boot.
// A milestone party (fresh-days-and-wardrobe D3) is the same party for a grown-up's day 14/30/50/100: no
// size tween, the milestone banner, and at the pop the wardrobe commit (milestone, every skipped piece, worn).
enum class PartyKind : uint8_t { Stage, Milestone };
struct Party { bool active = false; uint32_t t0 = 0; uint8_t phase = 0; uint8_t target = 0; PartyKind kind = PartyKind::Stage; };
static Party s_party;

// Once a loop pass, the modals closed or not: the hold on the name (renaming, above).
static void renameTick(uint32_t now) {
  const life::LifeRec& r = activeLife();
  const bool can = s_mode == Mode::Normal && !s_eggOn && !s_pickerOpen && !namepad::isOpen() && !s_party.active &&
                   r.kind == (uint8_t)life::Kind::Hatched && life::named(r);
  const bool done = s_renameHold.update(s_touchDown, can && hud::nameRect().contains(s_tx, s_ty), now);
  const bool pink = can && s_renameHold.holding();
#ifdef DEBUG_KEYS
  static bool s_pinkLog = false;
  if (pink != s_pinkLog) { s_pinkLog = pink; Serial.printf("[life] name %s\n", pink ? "held (pink)" : "let go"); }
#endif
  hud::setNameHeld(pink);
  if (done) openRename();
}

static const uint32_t PARTY_TWEEN_AT = 500, PARTY_TWEEN_MS = 600, PARTY_GIFT_AT = 1200;
static bool headForFx(int& x, int& y, int& halfW);

// The milestone a party is owed (D3), 0 = none: a hatched, named grown-up whose growing-up parties have all
// played, on a life day past a milestone it has not celebrated. `milestone` only rises, so a clock that steps
// back owes nothing. Without a clock the day stops at 46: days 50 and 100 wait for the calendar.
static uint8_t milestoneDue() {
  const life::LifeRec& r = activeLife();
  if (r.kind != (uint8_t)life::Kind::Hatched || !life::named(r) || r.celebrated != (uint8_t)life::Stage::Grown) return 0;
  const uint8_t m = life::milestoneFor(life::currentDay(r, lifeUtc(), lifeTz()));
  return m > activeWardrobe().milestone ? m : 0;
}

static void startParty(uint32_t now) {
  life::LifeRec& r = activeLife();
  s_party = {true, now, 0, r.stage, PartyKind::Stage};
  static const TextId GREW[] = {TextId::GrewKid, TextId::GrewKid, TextId::GrewKid, TextId::GrewTeen, TextId::GrewAdult};
  char buf[48];
  snprintf(buf, sizeof(buf), tr(GREW[r.stage > 4 ? 4 : r.stage]), life::named(r) ? r.name : activeSpecies().displayName);
  int hx = 160, hy = 90, hw = 0;
  headForFx(hx, hy, hw);
  fx::burst(fx::Particle::Star, hx, hy, 6, 50);
  fx::burst(fx::Particle::Spark, hx, hy, 6, 60);
  fx::burst(fx::Particle::Heart, hx, hy + 20, 4, 50);
  fx::banner(buf, fx::Burst::Stars);
  // style-reveal D1: a grown-up's party then says what it loves, queued so the gift pops on in between
  static const TextId LOVES[] = {TextId::LovesSparkly, TextId::LovesSporty, TextId::LovesSleepy, TextId::LovesFoodie};
  static_assert(sizeof(LOVES) / sizeof(LOVES[0]) == (unsigned)life::Style::Foodie, "one style banner per Style");
  if (r.stage == (uint8_t)life::Stage::Grown && r.style >= (uint8_t)life::Style::Sparkly &&
      r.style <= (uint8_t)life::Style::Foodie) {
    snprintf(buf, sizeof(buf), tr(LOVES[r.style - 1]), life::named(r) ? r.name : activeSpecies().displayName);
    fx::banner(buf);
  }
  Serial.printf("[life] party start: %s stage %u -> %u style %u\n", activeSpecies().name, r.celebrated, r.stage, r.style);
}

// The milestone party (D3): confetti and "%s is 2 weken!" for the highest milestone reached (a skip plays one
// party), then at the pop every piece in (milestone, target] and the newest of them worn. Phase 1 at once: no tween.
static void startMilestoneParty(uint32_t now, uint8_t target) {
  const life::LifeRec& r = activeLife();
  s_party = {true, now, 1, target, PartyKind::Milestone};
  static const TextId MS[] = {TextId::Milestone14, TextId::Milestone30, TextId::Milestone50, TextId::Milestone100};
  static_assert(sizeof(MS) / sizeof(MS[0]) == life::MILESTONES, "one banner per milestone");
  char buf[48];
  snprintf(buf, sizeof(buf), tr(MS[target - 1]), life::named(r) ? r.name : activeSpecies().displayName);
  int hx = 160, hy = 90, hw = 0;
  headForFx(hx, hy, hw);
  fx::burst(fx::Particle::Star, hx, hy, 6, 50);
  fx::burst(fx::Particle::Spark, hx, hy, 6, 60);
  fx::burst(fx::Particle::Heart, hx, hy + 20, 4, 50);
  fx::banner(buf, fx::Burst::Stars);
  Serial.printf("[life] milestone start: %s day %lu milestone %u -> %u\n", activeSpecies().name,
                (unsigned long)life::currentDay(r, lifeUtc(), lifeTz()), activeWardrobe().milestone, target);
}

// The milestone party's pop: the wardrobe commit (D3). The life record is not touched. A power cut before it
// replays the party; the commit is one blob write, so a cut cannot leave the pieces without the milestone.
static void popMilestone(uint32_t now) {
  const life::LifeRec& r = activeLife();
  life::WardrobeRec& w = activeWardrobe();
  const life::WardrobeRec before = w;
  if (s_party.target > w.milestone) {
    w.msPieces |= life::milestonePiecesEarned(w.milestone, s_party.target);
    w.milestone = s_party.target;
  }
  const life::Piece given = life::newestGiven(r.gifts, r.gifts, before, w);
  if (given != life::Piece::None) w.worn = (uint8_t)given;   // None: nothing new, the choice stays
  wardrobe_save::commit();
  gift::wear(activeWornPiece(), now, true);
  Serial.printf("[life] milestone done: %s milestone %u pieces 0x%X (+0x%X) worn %u\n", activeSpecies().name, w.milestone,
                w.msPieces, (unsigned)(w.msPieces & ~before.msPieces), w.worn);
  wardrobe_save::log(activeSpeciesIndex(), r.gifts, "milestone");
}

static void tickParty(uint32_t now) {
  const uint32_t t = now - s_party.t0;
  life::LifeRec& r = activeLife();
  if (s_party.kind == PartyKind::Milestone) {
    if (t >= PARTY_GIFT_AT) {
      s_party.active = false;
      popMilestone(now);
    }
    return;
  }
  if (s_party.phase == 0 && t >= PARTY_TWEEN_AT) {
    s_party.phase = 1;
    const life::StageProfile p = life::stageProfile((life::Stage)s_party.target);
    s_bodyScale = p.body;
    pet_view::setProportions(p.body, p.head, p.eyeBoost, PARTY_TWEEN_MS, now);
  }
  if (s_party.phase == 1 && t >= PARTY_GIFT_AT) {
    const uint8_t earned = life::giftsEarned(r.celebrated, s_party.target, r.style);
    const uint8_t giftsBefore = r.gifts;
    r.gifts |= earned;
    r.celebrated = s_party.target;
    s_party.active = false;
    // The new gift goes on, whatever was chosen (wardrobe: "a new piece goes on at its party"). The wardrobe
    // is committed before the life record: a power cut in between leaves an unowned choice (auto) and the
    // party replays. None = nothing new: the choice stays.
    life::WardrobeRec& w = activeWardrobe();
    const life::Piece given = life::newestGiven(giftsBefore, r.gifts, w, w);
    if (given != life::Piece::None) {
      w.worn = (uint8_t)given;
      wardrobe_save::commit();
    }
    gift::wear(activeWornPiece(), now, true);
    updateAgeSlot();
    save::markLifeDirty();
    save::writeLifeNow();
    Serial.printf("[life] party done: %s celebrated %u, gifts 0x%02X (+0x%02X)\n", activeSpecies().name, r.celebrated,
                  r.gifts, earned);
  }
}

static void onEggPress(lv_event_t*) {
  if (s_eggTaps < 255) s_eggTaps++;
  egg::wobble(millis());
}

// The egg's back arrow (safer-choices D5): the pet that was on screen before it, else (after a restart) the first
// hatched one; -1 = none has hatched yet, so there is no arrow.
static int eggBackTarget() {
  auto hatched = [](int i) { return i >= 0 && i < speciesCount() && save::lifeRec(i).kind == (uint8_t)life::Kind::Hatched; };
  if (hatched(s_beforeEgg)) return s_beforeEgg;
  for (int i = 0; i < speciesCount(); i++) if (hatched(i)) return i;
  return -1;
}
static void onEggBack(lv_event_t*) {
  const int i = eggBackTarget();
  if (!s_eggOn || i < 0) return;
  Serial.printf("[life] egg back: %s (warmth %u) -> %s\n", activeSpecies().name, activeLife().warmth, speciesAt(i).name);
  s_pendingSwap = i;                     // the normal swap atop the next loop(): it freezes the egg and saves its warmth
  holdTouch();
}

static void enterEggScreen(uint32_t now) {
  s_eggOn = true;
  s_eggTaps = 0;
  s_eggRem = 0;
  s_eggLast = now;
  const life::LifeRec& r = activeLife();
  s_eggSavedW = r.warmth;
  eat.active = play_.active = cln.active = slp.active = s_bubble.active = false;
  fx::clear();
  gift::wear(life::Piece::None, now, false);
  updateAgeSlot();
  pet_view::setVisible(false);
  actionbar::setVisible(false);
  hud::setVisible(false);
  egg::setGround(GROUND_COLOR);
  egg::show(activeSpecies().egg, life::crackLevel(r.warmth));
  egg::showBack(eggBackTarget() >= 0);
  Serial.printf("[life] egg screen: %s warmth %u cracks %u, back arrow %s\n", activeSpecies().name, r.warmth, life::crackLevel(r.warmth),
                eggBackTarget() >= 0 ? speciesAt(eggBackTarget()).name : "none");
}

static void leaveEggScreen() {
  s_eggOn = false;
  egg::hide();
  actionbar::setVisible(true);
  hud::setVisible(true);
}

// Make the screen match the ACTIVE record: Unstarted becomes an Egg the first time the animal is
// active; an Egg shows the egg screen; a Hatched animal shows the pet at its stage's proportions.
static void syncEggScreen(uint32_t now) {
  life::LifeRec& r = activeLife();
  if (r.kind == (uint8_t)life::Kind::Unstarted) {
    life::clear(r, life::Kind::Egg);
    save::markLifeDirty();
    Serial.printf("[life] egg started: %s\n", activeSpecies().name);
  }
  if (r.kind == (uint8_t)life::Kind::Egg) {
    if (!s_eggOn) enterEggScreen(now);
    return;
  }
  if (s_eggOn) leaveEggScreen();
  applyStageProfile(now);
}

// --- the rooms: when navigation rests and where the view goes (grove-and-rooms D2, D8) ---
// The view is pinned to the Grove for an egg and while the pet is at school or grandma's (the Grove
// offers call-home and the animals button there; no room has anything to do).
static bool viewPinned() { return s_eggOn || pet.presence() != Presence::Home; }

// THE predicate for room changes (D2): the tabs, and later the shortcuts, act only while it holds.
// Off in every mode but Normal (bath, open bedtime blanket + lamp, catch, memory), for
// an egg, and while away or at school. A tucked-in, sleeping pet keeps it (night meal, medicine).
static bool navAllowed() { return s_mode == Mode::Normal && !viewPinned(); }

// An automatic move (D8): instant, no room name in the badge (that is only for the child's own tab tap).
static void autoRoom(int room, const char* why, bool logSame) {
  const bool same = rooms::current() == room;
  if (same && !logSame) return;
  Serial.printf("[rooms] auto -> %d (%s)%s\n", room, why, same ? ", already there" : "");
  if (!same) rooms::go(room, false);
}

// Once per loop pass (after the care tick + flag refresh, above every early return) and after every
// mode change: pin the view to the Grove (egg, away or school starting, a swap to an egg) and push
// navAllowed() to the tabs. LVGL is touched only when something changes.
static void barSync();
static void roomsSync() {
  if (viewPinned() && rooms::current() != rooms::GROVE)
    autoRoom(rooms::GROVE, s_eggOn ? "egg" : pet.presence() == Presence::School ? "school" : "grandma's", false);
  barSync();   // the Grove's page follows the pet: away / school -> call-home + animals (no room change for it)
  static int8_t s_nav = -1;
  const bool on = navAllowed();
  if (s_nav == (on ? 1 : 0)) return;   // (-1 at boot: the first call always pushes)
  s_nav = on ? 1 : 0;
  rooms::setNavVisible(on);
  Serial.printf("[rooms] nav %s (mode %u, egg %d, presence %u)\n", on ? "on" : "off", (unsigned)s_mode, (int)s_eggOn,
                (unsigned)pet.presence());
}

// The screen lights from dark (a tap, BOOT or a schedule edge), before the first lit frame (D8,
// power-saving): the Grove for an egg / away / school, else the Bedroom in the night window, else
// the Grove. The flags are fresh here: the wake pass charged the gap and refreshed them.
static void wakeRoom() {
  if (viewPinned()) autoRoom(rooms::GROVE, s_eggOn ? "wake: egg" : pet.presence() == Presence::School ? "wake: school" : "wake: grandma's", true);
  else if (pet.night()) autoRoom(rooms::BEDROOM, "wake: night", true);
  else autoRoom(rooms::GROVE, "wake: day", true);
}

// The egg is full: burst open. Needs start full, the rig shows at baby proportions at once,
// and the record becomes a Hatched baby on day 1 (naming comes next, group 3).
static void hatchNow(uint32_t now) {
  life::LifeRec& r = activeLife();
  life::hatch(r, lifeUtc());
  pet.load(100, 100, 100, 100, 0);                 // a fresh baby: full needs, no poop
  applyNeedRate();                                 // babies' needs fall x1.5
  leaveEggScreen();
  s_wasHome = pet.presence() == Presence::Home;
  pet_view::setVisible(s_wasHome);
  applyStageProfile(now);
  engine.forcePose(shownEmotion());
  engine.enterIdle(now);
  lastStats[0] = lastStats[1] = lastStats[2] = lastStats[3] = 255;   // meters + poop refresh this frame
  lastPoop = 255;
  fx::burst(fx::Particle::Star, egg::CX, egg::CY, 6, 46);
  fx::burst(fx::Particle::Spark, egg::CX, egg::CY, 6, 56);
  fx::banner(tr(TextId::Hatched), fx::Burst::Stars);
  scheduleNaming(now, NAME_AFTER_HATCH_MS);        // the keypad opens once the baby has had its moment
  save::markDirty();
  save::markLifeDirty();
  save::writeNow(pet);
  save::writeLifeNow();
  Serial.printf("[life] hatched %s epoch %lu\n", activeSpecies().name, (unsigned long)r.hatchEpoch);
}

// One egg frame: warmth from taps (only), cracks, save progress, hatch at 100.
static void eggTick(uint32_t now) {
  egg::tick(now);
  egg::setGround(GROUND_COLOR);
  const int32_t sinceStep = (int32_t)(now - s_eggLast);   // signed: a swap sets s_eggLast from a millis() a few ms AFTER this frame's `now`
  if (sinceStep < (int32_t)EGG_STEP_MS) return;           // (unsigned, that wrapped to ~4e9 ms and hatched a fresh egg at once)
  const uint32_t el = (uint32_t)sinceStep;
  s_eggLast = now;
  const uint8_t taps = s_eggTaps;
  s_eggTaps = 0;
  life::LifeRec& r = activeLife();
  const uint8_t crackBefore = life::crackLevel(r.warmth);
  const bool full = life::eggStep(r, s_eggRem, el, taps);
  const uint8_t crack = life::crackLevel(r.warmth);
  if (crack != crackBefore) {
    egg::setCracks(crack);
    egg::wobble(now);
    Serial.printf("[life] egg cracks %u (warmth %u)\n", crack, r.warmth);
  }
  // Save progress: on each crack, every ~5 points, and once on reaching full (the throttled save::tick
  // does the write; a full egg waiting in the dark must not re-mark it every step).
  if (crack != crackBefore || r.warmth >= s_eggSavedW + 5 || (full && s_eggSavedW < 100)) {
    s_eggSavedW = r.warmth;
    save::markLifeDirty();
  }
  // The hatching moment is meant to be seen (banner, sparkle, then naming): a full egg on a dark timer
  // wake waits, warm, and hatches on the first lit pass (the touch that lights the screen). Warmth comes
  // from taps only now, so the screen is lit when it fills; this stays as a guard.
  if (full && !s_dark) hatchNow(now);
}

static void animalsFace();   // the animals button's face (with the room bars, below)

// Apply a latched species swap as ONE atomic sequence (AD-13). Only ever called
// from the top of loop(), never inline mid-frame, so no frame straddles two
// species. Nothing big is (re)allocated.
static void applySpeciesSwap(int idx) {
  if (idx < 0 || idx >= speciesCount() || idx == activeSpeciesIndex()) return;

  setMode(Mode::Normal);                // a swap always leaves any mode first (D2)
  s_read = PendingRead();               // a read started on the old animal never counts (books D3)

  // 1. cancel every in-flight animation + reset pose ownership (a pending party stays pending)
  s_party.active = false;
  s_revealBurst = grove::UNLOCK_COUNT;   // the old animal's grove sparkle (its reveal itself has played and is saved)
  eat.active = play_.active = cln.active = slp.active = s_bubble.active = false;
  play_.nbx = play_.nby = -999;
  s_kickPose = -1;

  // 2. keep the CURRENT animal and switch species (every-animal-alive D2: whole objects are exchanged).
  //    Its save block (an egg's too: an egg is not live, so no later write captures it), then the whole
  //    object into the herd: live when hatched (it keeps living off screen with its own accumulators,
  //    night level and grumpy countdown), frozen when an egg. store() unshows the copy and ends its nap.
  const int oldIdx = activeSpeciesIndex();
  save::captureActive(pet);
  s_herd.store(oldIdx, pet, save::lifeRec(oldIdx).kind == (uint8_t)life::Kind::Hatched);
  if (save::lifeRec(oldIdx).kind == (uint8_t)life::Kind::Hatched && save::lifeRec(idx).kind != (uint8_t)life::Kind::Hatched)
    s_beforeEgg = oldIdx;                // the egg's back arrow returns here
  setActiveSpecies(idx);

  // 3. the NEW animal's own care state, parts and anim state. A live animal comes back as the whole
  //    object (take() makes it active and shown). An egg or a first pick starts from a fresh Pet and its
  //    saved block (no runtime field of the previous animal leaks in), then gets the world's levels now,
  //    not at the next flag refresh (that would read as a schedule edge): the night (its first setNight:
  //    the level, as at boot), its own school flag (hatch-day exempt) and the offline nap. Stage rate below.
  if (!s_herd.take(idx, pet)) {
    const bool nap = pet.napping();
    pet = Pet();
    save::loadActive(pet);
    if (s_nightLevel >= 0) pet.setNight(s_nightLevel == 1);
    pet.setSchool(schoolFor(idx));
    pet.setNap(nap);
  }
  groveScore("swap");                 // the newly active animal's open day (D12); the bar shows its own stars
  applyNeedRate();                    // the new animal's stage rate (and every off-screen one's)
  s_napAwakeMs = 0; pet.setStageNap(false);
  anim::onSpeciesChanged();
  showBall(false); showKite(false, 0);
  fx::clear();                        // nothing of the old animal's bursts / bubble / banner lingers
  s_ballOk = false;                   // reloaded for the new species when a kick starts
  pet_view::onSpeciesChanged();       // place; attach the rig (copies the parts into the arena)
  engine.forcePose(shownEmotion());
  engine.enterIdle(millis());
  s_wasHome = pet.presence() == Presence::Home;   // an animal loaded at grandma's stays hidden
  pet_view::setVisible(s_wasHome);

  // 4. the NEW biome's palette at the current phase, then repaint the world
  setSkyPhase(currentSkyPhase());
  ui::onSpeciesChanged();
  refreshHudName();
  animalsFace();                      // the animals button shows the new animal's face
  pethit::setBox(spriteX(), spriteY(), spriteW(), spriteH());
  s_cdDown = s_cdSession = false; s_cdBeats = 0; s_happyUntil = 0;
  lastStats[0] = lastStats[1] = lastStats[2] = lastStats[3] = 255;   // meters + poop refresh this frame
  lastPoop = 255;
  syncEggScreen(millis());            // an unstarted animal becomes its own egg; a hatched one shows at its stage
  s_nameAt = 0;
  scheduleNaming(millis(), NAME_AFTER_BOOT_MS);   // hatched but unnamed (a power cut mid-naming): ask again
  save::writeNow(pet);
  save::writeLifeNow();
  Serial.printf("[swap] now %s\n", activeSpecies().name);
  logHeap("swap");
}

// --- animal picker (the Grove's animals button) ---
// A full-screen panel on lv_layer_top(): 4-column grid of tiles (face + name),
// back button. Each face is the species' head, ears/crest, pupils and smile
// drawn straight from its part set in flash, scaled to fit (rig/face_icon): no
// decode, no pixel buffer, and the parts arena is never touched. While it's up
// the scene is hidden.
// Its buttons act on lift (ui/taps); the gear is a hold.
static const uint32_t HOLD_GRACE_MS = tap::HOLD_GRACE_MS;   // the gear's hold bridges brief touch flicker at the panel edge

static const int PK_COLS = 4, PK_PAGE = 8;   // two rows of tiles per page; "more" pages beyond
static const int PK_TW = 72, PK_TH = 80, PK_GAP = 5, PK_ICON = 64, PK_EGG_H = 54;

static lv_obj_t* s_pk = nullptr;             // panel (exists only while open)
static lv_obj_t* s_pkBody;                   // title + grid + bottom row (hidden during "swapping...")
static lv_obj_t* s_pkTile[PK_PAGE];
static lv_obj_t* s_pkFace[PK_PAGE];          // the tile's face container (rebuilt per page)
static lv_obj_t* s_pkBadge[PK_PAGE];         // the tile's badge image (every-animal-alive D9), null when it has none
static lv_obj_t* s_pkName[PK_PAGE];
static lv_obj_t* s_pkMore;
static lv_obj_t* s_pkBatt = nullptr;         // the battery icon's box in the bottom row (battery-awareness D4); null when the picker is closed
static int s_pkBattLog = -1;                 // the last look logged (tone * 8 + steps), -1 = none yet this open: pickerBattery() logs on a change only
static lv_obj_t* s_pkSwapping;
static const uint32_t GEAR_HOLD_MS = 3000;   // grown-ups' gear: only a 3 s hold opens the confirm (D13)
static const uint32_t GEAR_HINT_MS = 3000;   // a tap shows "hold for 3 s" in the title this long
static uint32_t s_gearAt = 0;                // gear pressed at (0 = not held)
static uint32_t s_gearUpAt = 0;              // finger left the gear at (0 = still on it); HOLD_GRACE_MS bridges flicker
static uint32_t s_gearHintUntil = 0;         // the title shows the gear hint until then (0 = title as usual)
static lv_obj_t* s_pkTitle;
static int s_pkPage = 0;
// The egg confirm (inside s_pk, so it is built and deleted with the picker): an unhatched animal's tap
// asks first: it is cheap and says what will happen (the egg screen has a back arrow, safer-choices D5).
static lv_obj_t* s_pkAsk;                    // egg + question + back / yes (hidden until asked)
static lv_obj_t* s_pkAskEgg = nullptr;       // the asked animal's egg (rebuilt per question)
static int s_pkAskIdx = -1;                  // the animal being asked about (-1 = none)

static int pickerPages() { return (speciesCount() + PK_PAGE - 1) / PK_PAGE; }

// The badge a tile shows (D9): the active animal's from `pet`, an off-screen one's from the herd; an egg, an
// unstarted animal or a slot the herd does not run gets none. The night-window flag is logHerd's (pet.night()).
static herd::Badge pickerBadgeFor(int i, bool hatched) {
  if (!hatched) return herd::Badge::None;
  if (i == activeSpeciesIndex()) return herd::badge(pet, true, pet.night());
  if (s_herd.offScreen(i)) return herd::badge(s_herd.at(i), true, pet.night());
  return herd::Badge::None;
}

static void pickerFill(int page) {
  s_pkPage = page;
  const int active = activeSpeciesIndex();
  for (int slot = 0; slot < PK_PAGE; slot++) {
    const int i = page * PK_PAGE + slot;
    if (s_pkBadge[slot]) { lv_obj_delete(s_pkBadge[slot]); s_pkBadge[slot] = nullptr; }   // before any `continue`: "more" refills the same tiles
    if (i >= speciesCount()) { draw::show(s_pkTile[slot], false); continue; }
    const Species& s = speciesAt(i);
    const life::LifeRec& lr = save::lifeRec(i);
    const bool hatched = lr.kind == (uint8_t)life::Kind::Hatched;
    draw::show(s_pkTile[slot], true);
    // The given name for the pet once it has one, else the animal's default; an unhatched animal shows its egg.
    lv_label_set_text(s_pkName[slot], hatched && life::named(lr) ? lr.name : s.displayName);
    lv_obj_set_style_border_width(s_pkTile[slot], i == active ? 3 : 0, 0);   // pink ring on the current animal
    if (s_pkFace[slot]) lv_obj_delete(s_pkFace[slot]);
    if (!s.parts) {                       // no parts rig: a dimmed sleeping egg, not pickable
      s_pkFace[slot] = egg::drawIcon(s_pkTile[slot], &s.egg, PK_EGG_H);
      lv_obj_set_style_opa(s_pkFace[slot], LV_OPA_40, 0);
    } else if (hatched) {
      s_pkFace[slot] = buildFaceIcon(s_pkTile[slot], s.parts, PK_ICON);
    } else {                              // Unstarted / Egg: a small egg in its own look
      s_pkFace[slot] = egg::drawIcon(s_pkTile[slot], &s.egg, PK_EGG_H);
    }
    if (s_pkFace[slot]) lv_obj_align(s_pkFace[slot], LV_ALIGN_TOP_MID, 0, hatched && s.parts ? 2 : 2 + (PK_ICON - PK_EGG_H) / 2);
    s_pkBadge[slot] = pickerbadge::add(s_pkTile[slot], pickerBadgeFor(i, hatched && s.parts));   // after the face: it draws over it; null = no object
  }
  draw::show(s_pkMore, pickerPages() > 1);
}

static void buildPicker();
static void pickerBattery();            // the battery icon, from the one Monitor (defined with the battery, below)
static void openPicker() {
  if (s_mode != Mode::Normal) return;   // the picker opens only in Normal (D2)
  buildPicker();                        // built on open, deleted on close: ~11 KB only while up
  s_pickerOpen = true;
  draw::show(ui::sceneRoot(), false);   // the scene is hidden while the picker covers it
  draw::show(s_pkBody, true);
  draw::show(s_pkSwapping, false);
  pickerFill(0);
  draw::show(s_pk, true);
  holdTouch();                          // the finger that opened it must lift first
  logHeap("picker open");
}

static void hidePicker() {
  if (s_pk) lv_obj_delete_async(s_pk);  // async: may be called from one of its own events
  s_pk = nullptr;
  s_pkBatt = nullptr;                   // (deleted with the panel: pickerBattery() is a no-op until the next build)
  s_pkAskEgg = nullptr;                 // (deleted with the panel)
  s_pkAskIdx = -1;
  s_gearAt = 0;
  s_gearUpAt = 0;
  s_gearHintUntil = 0;
  draw::show(ui::sceneRoot(), true);
  ui::repaint();
  s_pickerOpen = false;
  holdTouch();
}

static void closePicker() {
  hidePicker();
  logHeap("picker closed");
}

static void onPickerTile(lv_event_t* e) {
  const int i = s_pkPage * PK_PAGE + (int)(intptr_t)lv_event_get_user_data(e);
  if (i >= speciesCount()) return;
  if (!speciesAt(i).parts) return;       // no parts rig: a sleeping egg, it ignores taps
  if (i == activeSpeciesIndex()) { closePicker(); return; }   // current -> no change
  if (save::lifeRec(i).kind != (uint8_t)life::Kind::Hatched) {   // an egg: ask first
    s_pkAskIdx = i;
    s_gearAt = s_gearUpAt = 0;
    if (s_pkAskEgg) lv_obj_delete(s_pkAskEgg);
    s_pkAskEgg = egg::drawIcon(s_pkAsk, &speciesAt(i).egg, 72);
    if (s_pkAskEgg) lv_obj_move_to_index(s_pkAskEgg, 0);   // the egg above the question
    draw::show(s_pkBody, false);
    draw::show(s_pkAsk, true);
    question::arm();                     // built with the picker, shown now: a quick double tap must not say yes
    holdTouch();
    Serial.printf("[swap] egg confirm: %s\n", speciesAt(i).name);
    return;
  }
  draw::show(s_pkBody, false);           // transient "swapping..." beat (UX-DR4)
  draw::show(s_pkSwapping, true);
  s_pendingSwap = i;                     // rendered (lv_refr_now) + applied atop the next loop()
}
static void onPickerAskYes(lv_event_t*) {
  if (s_pkAskIdx < 0) return;
  draw::show(s_pkAsk, false);
  draw::show(s_pkSwapping, true);
  s_pendingSwap = s_pkAskIdx;            // as a tile tap: rendered + applied atop the next loop()
  s_pkAskIdx = -1;
}
static void onPickerAskBack(lv_event_t*) {   // no: back to the tiles, nothing changed
  s_pkAskIdx = -1;
  draw::show(s_pkAsk, false);
  draw::show(s_pkBody, true);
  holdTouch();
}
static void onPickerBack(lv_event_t*) { closePicker(); }
static void onPickerMore(lv_event_t*) { pickerFill((s_pkPage + 1) % pickerPages()); }
// Press stamps the hold; release / press-lost only marks the finger up. loop() times both: a
// re-press within HOLD_GRACE_MS continues the same hold (the panel flickers), else it was a tap.
static void onPickerGear(lv_event_t* e) {
  if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
    if (!s_gearAt || !s_gearUpAt) { s_gearAt = millis(); if (!s_gearAt) s_gearAt = 1; }
    s_gearUpAt = 0;
  } else if (s_gearAt) {
    s_gearUpAt = millis(); if (!s_gearUpAt) s_gearUpAt = 1;
  }
}

// Picker controls take their look from theme::picker* (candy-redesign 1.4).
static lv_obj_t* pickerButton(lv_obj_t* parent, int w, int h, lv_style_t* style, lv_style_t* pressed) {
  lv_obj_t* b = draw::obj(parent, 0, 0, w, h);
  lv_obj_add_style(b, style, 0);
  lv_obj_add_style(b, pressed, LV_STATE_PRESSED);
  lv_obj_set_flag(b, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_set_style_border_color(b, theme::col(theme::PINK_DEEP), 0);
  lv_obj_set_style_border_width(b, 0, 0);
  return b;
}
static lv_obj_t* label(lv_obj_t* parent, const char* text) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);   // colour + font inherit from the panel / tile / button style
  return l;
}

static void buildPicker() {
  s_pk = draw::obj(lv_layer_top(), 0, 0, SCR_W, SCR_H);
  lv_obj_set_flag(s_pk, LV_OBJ_FLAG_CLICKABLE, true);   // absorbs taps: nothing reaches the care buttons
  lv_obj_add_style(s_pk, &theme::pickerPanel, 0);

  // Body: title, grid, bottom row — a centred flex column, so the layout adapts
  // to the number of tiles on the page.
  s_pkBody = draw::obj(s_pk, 0, 0, SCR_W, SCR_H);
  lv_obj_set_flex_flow(s_pkBody, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(s_pkBody, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(s_pkBody, PK_GAP, 0);
  s_pkTitle = label(s_pkBody, tr(TextId::PickChoose));

  lv_obj_t* grid = draw::obj(s_pkBody, 0, 0, PK_COLS * PK_TW + (PK_COLS - 1) * PK_GAP, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_style_pad_row(grid, PK_GAP, 0);
  lv_obj_set_style_pad_column(grid, PK_GAP, 0);
  for (int slot = 0; slot < PK_PAGE; slot++) {
    lv_obj_t* t = pickerButton(grid, PK_TW, PK_TH, &theme::pickerTile, &theme::pickerTilePressed);
    taps::onTap(t, onPickerTile, (void*)(intptr_t)slot);
    s_pkFace[slot] = nullptr;           // pickerFill builds it
    s_pkBadge[slot] = nullptr;
    s_pkName[slot] = label(t, "");
    lv_obj_set_width(s_pkName[slot], PK_TW - 4);   // an 8-letter name stays inside its tile
    lv_label_set_long_mode(s_pkName[slot], LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_align(s_pkName[slot], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_pkName[slot], LV_ALIGN_BOTTOM_MID, 0, -1);
    s_pkTile[slot] = t;
  }

  lv_obj_t* row = draw::obj(s_pkBody, 0, 0, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, 10, 0);
  lv_obj_t* back = pickerButton(row, 104, 34, &theme::pickerButton, &theme::pickerButtonPressed);   // 120 before the battery: 104 + 80 + 44 + 32 + 3 x 10 = 290 px
  taps::onTap(back, onPickerBack);
  lv_obj_center(label(back, tr(TextId::PickBack)));
  s_pkMore = pickerButton(row, 80, 34, &theme::pickerButton, &theme::pickerButtonPressed);
  taps::onTap(s_pkMore, onPickerMore);
  lv_obj_center(label(s_pkMore, tr(TextId::PickMore)));
  lv_obj_t* gear = pickerButton(row, 44, 34, &theme::pickerButton, &theme::pickerButtonPressed);   // grown-ups' settings (3 s hold)
  lv_obj_add_event_cb(gear, onPickerGear, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(gear, onPickerGear, LV_EVENT_RELEASED, nullptr);
  lv_obj_add_event_cb(gear, onPickerGear, LV_EVENT_PRESS_LOST, nullptr);
  lv_obj_t* gearImg = lv_image_create(gear);   // Fredoka has no LV_SYMBOL glyphs: a drawn gear icon
  lv_image_set_src(gearImg, &icon_gear);
  lv_obj_center(gearImg);
  lv_obj_set_flag(gearImg, LV_OBJ_FLAG_CLICKABLE, false);
  version::Version latest;
  if (update_check::available(latest)) {   // a newer version is known (update-notice D8): a dot for the grown-ups
    lv_obj_t* dot = draw::obj(gear, 0, 0, 10, 10);
    lv_obj_align(dot, LV_ALIGN_TOP_RIGHT, -3, 3);
    lv_obj_set_flag(dot, LV_OBJ_FLAG_CLICKABLE, false);   // a press on it is a press on the gear
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, theme::col(theme::SUN), 0);   // (the gear is PINK_DEEP, like the animals button's marker)
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    Serial.printf("[picker] gear dot: %u.%u.%u is newer than %s\n", latest.major, latest.minor, latest.patch, FW_VERSION);
  }
  s_pkBatt = pickerbattery::add(row);   // after the gear; not a button: a tap on it lands on the panel, which absorbs it
  s_pkBattLog = -1;
  pickerBattery();

  // The egg confirm: egg (added when asked), question, back / yes. Hidden until an egg's tile is tapped.
  s_pkAsk = draw::obj(s_pk, 0, 0, SCR_W, SCR_H);
  lv_obj_set_flex_flow(s_pkAsk, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(s_pkAsk, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(s_pkAsk, 12, 0);
  lv_obj_t* ask = label(s_pkAsk, tr(TextId::PickEggAsk));
  lv_obj_set_width(ask, SCR_W - 40);
  lv_label_set_long_mode(ask, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_set_style_text_align(ask, LV_TEXT_ALIGN_CENTER, 0);
  question::row(s_pkAsk, tr(TextId::PickBack), tr(TextId::PickEggYes), onPickerAskBack, onPickerAskYes);
  draw::show(s_pkAsk, false);
  s_pkAskEgg = nullptr;
  s_pkAskIdx = -1;

  s_pkSwapping = label(s_pk, tr(TextId::PickSwapping));
  lv_obj_center(s_pkSwapping);
}

// --- the wardrobe (fresh-days-and-wardrobe D8) ---
// BTN_WARDROBE opens Mode::Wardrobe: ui/wardrobe builds its panel on lv_layer_top() and deletes it on close,
// so it costs heap only while open. A tap on a tile wears the piece at once (with its pop) and saves `worn`.
// It closes on its button, on dark or a swap (both leave every mode), when the pet falls asleep or leaves,
// and after 60 s without a touch. The free heap is logged before open, at open and after close.
static const uint32_t WARDROBE_IDLE_MS = 60000;
static uint8_t s_wrHeapLog = 0;   // lvglPass()es until the closed panel's heap is logged (it is deleted async)

// The button's "now" (spec "The wardrobe button"): a hatched animal that owns a piece, at home (not away or at
// school) and awake. Not petAsleep(): its doze flag would pale the button on every idle doze.
static bool wardrobeAllowed() {
  const life::LifeRec& r = activeLife();
  return !s_eggOn && r.kind == (uint8_t)life::Kind::Hatched && life::ownedMask(r.gifts, activeWardrobe()) != 0 &&
         pet.presence() == Presence::Home && !pet.napping() && !pet.nightSleeping() && !pet.stageNapping();
}

static void onWardrobeChoose(life::Piece p) {
  life::WardrobeRec& w = activeWardrobe();
  const uint8_t v = p == life::Piece::None ? life::WORN_NOTHING : (uint8_t)p;
  if (w.worn != v) { w.worn = v; wardrobe_save::commit(); }   // an explicit choice, even of the auto piece
  gift::wear(p, millis(), true);
  Serial.printf("[wardrobe] %s chose %u\n", activeSpecies().name, (unsigned)p);
  wardrobe_save::log(activeSpeciesIndex(), activeLife().gifts, "chosen");
}

static void onWardrobeClose() {
  Serial.println("[wardrobe] close (button)");
  setMode(Mode::Normal);
}

// The settled style of a hatched grown-up, else None: the gate life::notePractice counts under, so the wardrobe's
// style tiles (a bar each, or the single "dag 7") agree with what the care counts toward.
static life::Style wardrobeStyle() {
  const life::LifeRec& r = activeLife();
  const bool grown = r.kind == (uint8_t)life::Kind::Hatched && r.stage == (uint8_t)life::Stage::Grown;
  return grown && r.style >= (uint8_t)life::Style::Sparkly && r.style <= (uint8_t)life::Style::Foodie ? (life::Style)r.style
                                                                                                    : life::Style::None;
}

static void wardrobeOpen() {
  Serial.printf("[wardrobe] heap %u before open\n", (unsigned)ESP.getFreeHeap());
  wardrobe::open(activeLife().gifts, wardrobeStyle(), activeWardrobe(), activeWornPiece(), tr(TextId::AgeFmt),
                 onWardrobeChoose, onWardrobeClose);
  Serial.printf("[wardrobe] heap %u open: %s, %d tiles on %d page(s), worn %u\n", (unsigned)ESP.getFreeHeap(),
                activeSpecies().name, wardrobe::tileCount(), wardrobe::pages(), (unsigned)activeWornPiece());
  holdTouch();
}

static void wardrobeClosed() {
  wardrobe::close();
  holdTouch();
  s_wrHeapLog = 2;                // the async delete runs in the next lvglPass(); log after it
}

// --- the room bars' state (grove-and-rooms D3): the status line, and the "not now" buttons ---
// The old context button's four actions each have a room now: call-home in the Grove (away page),
// medicine in the Bathroom, bedtime in the Bedroom, the snack in the Kitchen. Medicine is offered while
// the pet is sick, bedtime in the night window unless it is tucked in and asleep (a care action that wakes a
// tucked-in pet offers bedtime again, to tuck it back in); otherwise they are "not now" (pale).
// Called every frame; the widgets are touched only on a change.
static void applyStatus() {
  actionbar::setAvailable(ui::BTN_MEDS, pet.sick());
  actionbar::setAvailable(ui::BTN_BEDTIME, pet.night() && !(pet.tucked() && pet.nightSleeping()));
  actionbar::setAvailable(ui::BTN_WARDROBE, wardrobeAllowed());
  actionbar::setMarker(s_herd.othersNeedCare(pet.night()));   // the animals button's dot (every-animal-alive D9): another animal needs care
  static int statusShown = -1;
  const Presence at = pet.presence();
  if (s_nappedUntil && (int32_t)(millis() - s_nappedUntil) >= 0) s_nappedUntil = 0;
  const TextId status = at == Presence::Grandma ? TextId::MsgGrandma
                      : at == Presence::School  ? TextId::MsgSchool
                      : s_nappedUntil           ? TextId::MsgNapped
                                                : TextId::Count;
  if ((int)status != statusShown) { statusShown = (int)status; ui::setStatus(status); }
}


// --- idle chain: inputs and effects (power-saving D2-D4, D9) ---
// Activity = a touch (also on a dozing / dimmed screen: the touch still acts), a care action (those are
// touches), a BOOT press. It is called BEFORE the touch is handled (touchRead runs ahead of the widget
// events), so a FEED on a dozing pet feeds it. millis() is read fresh here: the machine's clock is
// wrap-safe only forwards, and loop()'s `now` can be older than a touch inside lv_timer_handler.
static bool petShownNow() { return pet.presence() == Presence::Home && !s_eggOn && pet_view::visible(); }

// Something is going on (D9): the idle reference is held until it ends.
static bool powerBusy() {
  return s_mode != Mode::Normal || eat.active || s_party.active || s_touchDown || play_.active;
  // (the egg's hatch sequence has no separate state: the egg screen is petShown=false and its taps are touches)
}

static void powerSetDim(bool dim) {
  if (dim == s_dimmed) return;
  s_dimmed = dim;
  if (!s_dark) backlight(dim ? BL_DIM : BL_FULL);   // dark: leaveDark() lights it, after a fresh frame
  lv_timer_set_period(lv_display_get_refr_timer(lv_display_get_default()), dim ? REFR_DIM_MS : REFR_FULL_MS);
  s_loopDelay = dim ? LOOP_DIM_MS : LOOP_FULL_MS;
}

// The idle chain would doze with a modal open: close it like Back (D9). The dark stop does the same (why "empty" / "boot").
static void powerCancelModals(const char* why = "idle") {
  if (s_pickerOpen) { Serial.printf("[power] picker closed (%s)\n", why); closePicker(); }
  if (namepad::isOpen()) {
    const bool renaming = life::named(activeLife());
    Serial.printf("[power] naming closed (%s, %s)\n", why, renaming ? "a rename: the name stays" : "stays pending");
    closeNaming();
    s_nameAt = 0;
    s_nameHeld = !renaming;             // a new pet's reopens (scheduleNaming) once the child is back; a rename does not
  }
}

static void powerApply(power::Result r) {
  using power::Stage;
  // No pose change on any stage (the doze is not a look): the dimmed and the relit pet show the same mood.
  s_dozing = (r.stage == Stage::Dozing || r.stage == Stage::Dimmed || r.stage == Stage::Dark) && petShownNow();
  if (r.changed) {
    static const char* const NAMES[] = {"awake", "doze", "dim", "dark"};
    Serial.printf("[power] %s\n", NAMES[(int)r.stage]);
    if (r.stage != Stage::Awake && (s_pickerOpen || namepad::isOpen())) powerCancelModals();
  }
  // Dark itself is applied at the top of loop() (powerDarkPoint): this only latches the stage, because
  // it also runs from touchRead inside lv_timer_handler.
  powerSetDim(r.stage == Stage::Dimmed || r.stage == Stage::Dark);
  // (empty: held until a lit wake after the recovery, battery-awareness D6; a dark stop's Close pass: held
  // through the dark, setup-deep-sleep D6)
  if (s_nameHeld && r.stage == Stage::Awake && !s_battEmpty && s_darkStop == DarkStop::None) { s_nameHeld = false; scheduleNaming(millis(), NAME_AFTER_BOOT_MS); }
}

static void powerStep() {
  powerApply(s_idle.update(millis(), powerBusy(), petShownNow(), kNoSleep));
}

static void powerActivity() {
  // Empty and dark (battery-awareness D6): a BOOT poll or a key does not leave Dark; only the dark point's
  // touch / BOOT wake does, and then only to show the charge-me screen.
  if (s_battEmpty && s_idle.stage() == power::Stage::Dark) return;
  const uint32_t now = millis();
  s_lastInteract = now;
  s_idle.activity(now);
  powerStep();
}

// --- touch: LVGL pointer input over the XPT2046 (D6) ---
// Raw pressed/released state, no debounce (distinct press edges). Wake-on-tap happens here, so the tap still reaches the
// widget under the finger.

// Raw XPT2046 read mapped to screen pixels (shared with setup mode via its Hooks).
#ifdef DEBUG_KEYS
// A scripted finger (DEBUG_KEYS '\\', '_', '?'): steps of position + time that stand in for the panel, so all that reads
// the touch sees it: holds, slides, contact drops, a held-back touch. (dbgTap below only taps an LVGL object.)
struct FingerStep { int16_t x, y; uint16_t ms; };   // x < 0: no contact
static FingerStep s_finger[16];
static int s_fingerN = 0;                            // 0 = the real panel
static uint32_t s_fingerAt = 0;
static bool fingerPoint(int& x, int& y) {
  uint32_t t = millis() - s_fingerAt;
  for (int i = 0; i < s_fingerN; i++) {
    if (t < s_finger[i].ms) {
      if (s_finger[i].x < 0) return false;
      x = s_finger[i].x; y = s_finger[i].y;
      return true;
    }
    t -= s_finger[i].ms;
  }
  s_fingerN = 0;
  Serial.println("[touch] script done");
  return false;
}
static void fingerRun(const char* script) {          // "30 13 2000;-1 0 100;30 13 1200"
  s_fingerN = 0;
  int n = 0;
  for (const char* p = script; p && *p && n < 16;) {
    int x, y, ms;
    if (sscanf(p, "%d %d %d", &x, &y, &ms) != 3) break;
    s_finger[n++] = FingerStep{(int16_t)x, (int16_t)y, (uint16_t)ms};
    p = strchr(p, ';');
    if (p) p++;
  }
  Serial.printf("[touch] script, %d steps: %s\n", n, script);
  s_fingerAt = millis();
  s_fingerN = n;
}
#endif

static bool touchPoint(int& x, int& y) {
#ifdef DEBUG_KEYS
  if (s_fingerN) return fingerPoint(x, y);
#endif
  if (!ts.touched()) return false;
  const TS_Point p = ts.getPoint();
  if (p.z <= 0) return false;   // ignore ghost / zero-pressure reads
  x = SCR_W - 1 - constrain(map(p.x, TS_MINX, TS_MAXX, 0, SCR_W), 0, SCR_W - 1);   // mirrored: TFT_ROTATION
  y = SCR_H - 1 - constrain(map(p.y, TS_MINY, TS_MAXY, 0, SCR_H), 0, SCR_H - 1);
  return true;
}

// --- the battery (battery-awareness D2, D7) ---
// ONE Monitor, fed only here. IO34 sees half the cell through the board's 100k/100k divider: 16 samples
// (analogReadMilliVolts: the chip's eFuse calibration), their mean and min-max spread x BATTERY_SCALE
// in cell millivolts. A read takes a few ms. When: every BATTERY_READ_MS while lit (loop), on every dark
// wake before anything is lit (powerDarkPoint), and a burst of RUN_READINGS at boot after Wi-Fi is off
// (setup), so the level, Empty included, is known before the first lit frame. Never while Wi-Fi is on:
// it is up only inside syncTime() and setup mode (which never returns here), and the guard below holds
// that should a later Wi-Fi user appear. A fake voltage (DEBUG_KEYS '=', -DBATTERY_FAKE_MV=N) replaces
// the samples with spread 0, so everything after them is the real path.
static battery::Monitor s_batt;
static uint32_t s_battNextAt = 0;   // millis() of the next lit read (every read pushes it on)
static uint32_t s_battLastAt = 0;   // millis() of the last read (0 = none yet)
static const uint8_t BATTERY_PIN = 34;
#ifdef BATTERY_FAKE_MV
static int s_battFakeMv = BATTERY_FAKE_MV;
#else
static int s_battFakeMv = 0;        // 0 = the real ADC
#endif
// The picker's battery icon (battery-awareness D4): steps and colour from the one Monitor, by the core's rule
// (battery::iconSteps / iconTone; hidden while Unknown). Called from buildPicker() and after every read while the
// picker is open; a no-op once it is closed (s_pkBatt is cleared with the panel). The widgets are touched, and
// the line logged, only when the look changes.
static void pickerBattery() {
  if (!s_pkBatt) return;
  const int pct = s_batt.percent();
  const battery::Tone tone = battery::iconTone(s_batt.level(), pct);
  const int steps = battery::iconSteps(pct);
  const int look = (int)tone * 8 + steps;
  if (look == s_pkBattLog) return;
  s_pkBattLog = look;
  pickerbattery::set(s_pkBatt, tone, steps);
  if (tone == battery::Tone::None) Serial.println("[picker] battery hidden");
  else Serial.printf("[picker] battery %d steps %s\n", steps, battery::toneName(tone));
}
static void readBattery(int n = 1) {
  if (WiFi.getMode() != WIFI_MODE_NULL) return;   // radio bursts sag the cell (D2): never with Wi-Fi up
  static bool s_adcReady = false;
  for (int r = 0; r < n; r++) {
    int mv = 0, spread = 0;
    if (s_battFakeMv) {
      mv = s_battFakeMv;
    } else {
      if (!s_adcReady) {             // the first read attaches the pin; the attenuation needs it attached
        analogReadMilliVolts(BATTERY_PIN);
        analogSetPinAttenuation(BATTERY_PIN, ADC_11db);   // 0..~3.1 V at the pin: the divided cell's 1.5-2.1 V
        s_adcReady = true;
      }
      int32_t sum = 0, lo = INT32_MAX, hi = INT32_MIN;
      for (int i = 0; i < 16; i++) {
        const int32_t v = analogReadMilliVolts(BATTERY_PIN);
        sum += v;
        if (v < lo) lo = v;
        if (v > hi) hi = v;
      }
      mv = (int)lroundf((float)sum / 16.f * BATTERY_SCALE);
      spread = (int)lroundf((float)(hi - lo) * BATTERY_SCALE);
    }
    const uint32_t now = millis();
    s_batt.feed(mv, spread, now);
    s_battLastAt = now ? now : 1;
    s_battNextAt = now + BATTERY_READ_MS;
    const int pct = s_batt.percent();
    if (pct >= 0) Serial.printf("[battery] %d mV (±%d) %d%% %s\n", mv, spread, pct, battery::levelName(s_batt.level()));
    else          Serial.printf("[battery] %d mV (±%d) --%% %s\n", mv, spread, battery::levelName(s_batt.level()));
  }
  // The empty stop (D6) follows the level here, after the reads. Lit: the stop is due at the next loop top
  // (powerDarkPoint). Dark (a dark wake read): only the flag, nothing lights. Any other level (Unknown too)
  // ends it silently; the next lit wake is the normal leaveDark + wakeRoom. Boot: setup() decides.
  const bool empty = s_batt.level() == battery::Level::Empty;
  if (empty && !s_battEmpty) {
    s_battEmpty = true;
    if (!s_dark) { s_darkStop = DarkStop::Close; s_darkStopWhy = DarkWhy::Empty; }   // (over a pending Boot stop)
    else Serial.println("[battery] empty (dark): stays dark");
  } else if (!empty && s_battEmpty) {
    s_battEmpty = false;
    if (s_darkStopWhy == DarkWhy::Empty) s_darkStop = DarkStop::None;
    s_chargeMeDue = false;
    Serial.println("[battery] empty: recovered");
  }
  // The red blink reads the level in its own tick (battBlinkAllowed). The picker's battery follows while it
  // is open (a no-op when closed).
  pickerBattery();
}
#ifdef DEBUG_KEYS
// DEBUG_KEYS '=': cycle the fake cell voltage off -> 3900 (Ok) -> 3655 (Low) -> 3620 (VeryLow) -> 3440 (Empty)
// -> off. The level follows after RUN_READINGS reads, as for a real cell.
static void battFakeStep() {
  static const int STEPS[] = {0, 3900, 3655, 3620, 3440};
  const int n = (int)(sizeof(STEPS) / sizeof(STEPS[0]));
  int i = 0;
  while (i < n && STEPS[i] != s_battFakeMv) i++;
  s_battFakeMv = i >= n ? 0 : STEPS[(i + 1) % n];   // a value off the list (a -DBATTERY_FAKE_MV) goes back to off
  if (s_battFakeMv) Serial.printf("[battery] DEBUG fake %d\n", s_battFakeMv);
  else              Serial.println("[battery] DEBUG fake off");
}
#endif

// --- the red blink (battery-awareness D5) ---
// IO22 is the RGB LED's red (common anode: low = lit). While the blink is allowed it goes low for
// BATTERY_BLINK_ON_MS every BATTERY_BLINK_MS: lit, from the loop without blocking (low now, high on a later
// pass); dark, on the silent pass of the wake that DarkTimer::Blink arms, as one blocking pulse (the panel
// sleeps). ONE tick consumes it (the loop, after the flags refresh, so a bedtime edge wake never blinks
// into the night) and darkTimerUs offers it under the same battBlinkAllowed(): an overdue offer is always
// consumed. The pads keep their level through light sleep: the dark point drives the pin high before it
// sleeps or restarts, a shutdown handler does on every esp_restart(), and a boot does first thing (setup).
static const uint8_t LED_RED = 22;
static uint32_t s_blinkNextAt = 0;   // millis() of the next blink; held at now while not allowed (due at once)
static uint32_t s_blinkOnAt   = 0;   // millis() the lit pulse began (0 = none)
// Very low or empty, and not the night: by the kept clock, the night window as fed to the animals
// (feedNight, so DEBUG_KEYS N / D / M count); with the clock unknown, not while the pet sleeps for the
// night (the offline nap included).
static bool battBlinkAllowed() {
  if (!BATTERY_BLINK) return false;                 // a build option, off by default (care_config.h; always 0 or 1)
  const battery::Level l = s_batt.level();
  if (l != battery::Level::VeryLow && l != battery::Level::Empty) return false;
  return s_timeSynced ? !pet.night() : !pet.nightSleeping();
}
static void battLedOff() {
  digitalWrite(LED_RED, HIGH);
  s_blinkOnAt = 0;
}
static void battLedOffAtRestart() { gpio_set_level((gpio_num_t)LED_RED, 1); }   // esp_register_shutdown_handler
static void battBlinkTick(uint32_t now, bool blocking) {
  if (s_blinkOnAt) {                                   // a lit pulse: end it on time, or at once when disallowed
    if (now - s_blinkOnAt >= BATTERY_BLINK_ON_MS || !battBlinkAllowed()) battLedOff();
    return;
  }
  if (!battBlinkAllowed()) { s_blinkNextAt = now; return; }
  if ((int32_t)(now - s_blinkNextAt) < 0) return;
  s_blinkNextAt = now + BATTERY_BLINK_MS;
  Serial.println("[battery] blink");
  digitalWrite(LED_RED, LOW);
  if (blocking) { delay(BATTERY_BLINK_ON_MS); battLedOff(); }
  else s_blinkOnAt = now ? now : 1;
}

// --- going dark and waking (power-saving D5, D6) ---
// ONE dark point: powerDarkPoint() at the very top of loop(). There no LVGL flush is in progress, and the
// same pass then charges the gap at the normal pet.update(now - lastTick) line (D7: one care path).
//   stage Dark, not applied  -> enterDark(): save, Serial.flush, backlight 0, panel sleep
//   stage Dark               -> darkSleep(): arm GPIO36/GPIO0 (+ timer), light sleep, classify the wake
//   lit wake                 -> s_idle activity / litWake: the pass runs dark (gap charged, flags refreshed,
//                               nothing rendered), the next loop top runs leaveDark()
//   silent wake              -> the pass runs dark, the next loop top sleeps again
//   stage not Dark, applied  -> leaveDark(): refresh the whole screen, DISPON, then backlight
// While dark nothing is rendered (lvglPass) and touchRead does not run.
enum class DarkWake : uint8_t { Touch, Boot, Timer, Unconfirmed };
static const char* const DARK_WAKE_NAME[] = {"touch", "boot", "timer", "unconfirmed"};
#ifdef DEBUG_KEYS
static bool s_dbgBootIsTouch = false;            // '5': the next BOOT wake from dark is classified as a touch
#endif
static const uint32_t SWALLOW_RELEASE_MS = 100;   // D6: the waking tap ends after a raw release this long
static uint32_t s_swallowUpAt   = 0;              // raw release seen at (0 = finger still down)
static uint32_t s_darkSleeps    = 0;              // light sleeps since boot (the log's #)
static uint32_t s_unconfirmed   = 0;              // GPIO wakes nobody confirmed (spurious / sub-threshold touch)
static uint32_t s_unconfLogAt   = 0;

// --- care across dark (power-saving D7) ---
// The device never sleeps across a moment that changes the world clock: the timer wakes it 1 s after
// the earliest one, the wake pass charges the gap (chargeCare, <= 60 s steps) under the flags that held
// for all of it, THEN refreshes the flags (refreshCareFlags). A flip found there is a schedule edge;
// the wake-time, bedtime and school-end edges light the screen (lightForEdge), every other wake goes
// dark again. Which edge it was is read from the flags after the wake, never from the armed timer.
static const uint32_t CARE_STEP_MS = 60000;           // <= 60 s steps: threshold timers start at the right minute
static bool s_wakePass = false;                       // this loop pass follows a dark wake: refresh flags + life now

// A baby's/kid's stage nap counts awake time in the dark too (D7: the nap start and end are dark moments).
// Same conditions as lifeBehaviourTick's counter, read BEFORE the flags refresh (they held for the gap).
static bool napCountsInDark() {
  const life::LifeRec& r = activeLife();
  if (r.kind != (uint8_t)life::Kind::Hatched || !life::napPolicy((life::Stage)r.stage).awakeMin) return false;
  return s_timeSynced && !s_eggOn && pet.presence() == Presence::Home && !pet.night() && !pet.schoolWindow() &&
         !pet.napping() && !pet.nightSleeping() && !pet.sick() && !pet.stageNapping();
}
static uint32_t napAwakeTargetMs() {
  return life::napPolicy((life::Stage)activeLife().stage).awakeMin * 60000u / NAP_SCALE_DIV;
}

// The care clock up to `now`: Pet::update in <= 60 s steps (a 6 h gap replays like 1 s steps, test_pet;
// sick onset at most one step early), for `pet` and every off-screen animal (every-animal-alive D3).
// Main's own world-clock moments that fall in a dark gap are applied here too, so the timer that woke
// for them is always consumed (never re-armed at 1 Hz): the offline nap (clock unknown) and, in the
// dark, the stage nap's awake count, start and end.
static void chargeCare(uint32_t now) {
  const uint32_t gap = now - lastTick;
  lastTick = now;
  if (inGameMode()) return;   // a game freezes every animal's care clock (play D5, every-animal-alive)
  // An egg on screen: its needs are frozen (hatch-and-grow), but the hatched animals off screen live on.
  bool herdFlags = false;
  for (uint32_t left = gap; ; ) {
    const uint32_t step = left > CARE_STEP_MS ? CARE_STEP_MS : left;
    if (!s_eggOn) pet.update(step);
    herdFlags |= s_herd.update(step);
    left -= step;
    if (!left) break;
  }
  // Only an off-screen flag change marks the save dirty; their meters ride the heartbeat (D6).
  if (herdFlags) { save::markDirty(); logHerd("change"); }
  // Clock unknown: no night window, so nap after NAP_AFTER_MS untouched (D7). The offline nap is the
  // world's: it runs with an egg on screen too, or the hatched animals off screen would decay with no
  // rest for as long as the egg is shown. `pet` (the egg's object then) carries the flag like any other
  // time: the touch wake, the swap and darkTimerUs all read pet.napping() as the world's nap.
  if (!s_timeSynced && !pet.napping() && now - s_lastInteract >= NAP_AFTER_MS) {
    pet.setNap(true);
    s_herd.setNap(true);
    logCare("offline nap");
  }
  if (s_eggOn) return;   // no stage nap for an egg (darkTimerUs arms it alike)
  const bool countNap = s_dark && napCountsInDark();
  if (s_dark) {
    if (pet.stageNapping() && s_napEndMs && (int32_t)(now - s_napEndMs) >= 0) wakeFromStageNap("done, dark");
    else if (countNap) {
      s_napAwakeMs += gap;
      if (s_napAwakeMs >= napAwakeTargetMs()) {
        const uint32_t late = s_napAwakeMs - napAwakeTargetMs();     // (<= the 1 s timer margin)
        const life::NapPolicy np = life::napPolicy((life::Stage)activeLife().stage);
        pet.setStageNap(true);
        s_napEndMs = now + np.napMin * 60000u / NAP_SCALE_DIV - late;
        if (s_napEndMs == 0) s_napEndMs = 1;
        Serial.printf("[life] nap start (%u min, dark)\n", (unsigned)np.napMin);
      }
    }
  }
}

// Refresh the night/school flags from the clock. ONLY after chargeCare charged the time up to now
// (the invariant: charge the gap, then refresh the flags). Logs a flip as a schedule edge and returns
// true for the edges that light the screen (D7, 5.2): the wake time, bedtime (tuck-in cue, unless
// already tucked in) and the end of school. School start is silent.
static bool refreshCareFlags() {
  const bool wasNight = pet.night(), wasSchool = pet.schoolWindow();
  updateDayNight(false);
  bool lights = false;
  if (pet.night() != wasNight) {
    const bool bed = pet.night();
    const bool l = !bed || !pet.state().tucked;
    lights |= l;
    logCare(bed ? "night start" : "night end");
    Serial.printf("[power] edge %s (%s)\n", bed ? "bedtime" : "wake", l ? "lights" : "dark");
  }
  if (pet.schoolWindow() != wasSchool) {
    const bool start = pet.schoolWindow();
    lights |= !start;
    logCare(start ? "school start" : "school end");
    Serial.printf("[power] edge %s (%s)\n", start ? "school start" : "school end", start ? "dark" : "lights");
  }
  return lights;
}

// A lighting edge while the chain is past Awake (dozing, dimmed or dark): the schedule wakes the screen
// and the chain starts over (power-saving "The schedule wakes the screen"). Dark: SLPOUT now, the next
// loop top relights after a fresh frame (leaveDark).
static void lightForEdge(uint32_t now) {
  if (s_idle.stage() == power::Stage::Awake) return;
  if (s_battEmpty) {                                 // battery-awareness D6: the edge is applied in the dark
    Serial.println("[battery] empty: the edge stays dark");
    return;
  }
  s_idle.litWake(now);
  if (s_dark) display::wake();
  powerStep();
}

// --- the nightly time check (power-saving D8) ---
// Once a night, at TIME_CHECK_MIN, while dark with a known clock: save, write the record, esp_restart();
// the quiet boot re-syncs the clock over Wi-Fi with the screen dark (Wi-Fi only works before LVGL). Lit
// at that moment: postponed to the next dark moment before the wake time, else skipped that night.
// ONE function decides (care::timeCheckUtc, with the RTC latch s_lastCheckUtc): the dark point consumes
// a due check, the dark timer only arms a future one.
static int64_t timeCheckAt(int64_t nowUtc) {   // 0 = none (clock unknown, no network to ask, no night)
  if (!s_timeSynced || !settings::values().ssid[0]) return 0;
  return care::timeCheckUtc(s_schedule, TIME_CHECK_MIN, nowUtc, tzOffsetMinutes(), s_lastCheckUtc);
}
static bool timeCheckDue() {
  const int64_t now = (int64_t)time(nullptr);
  const int64_t t = timeCheckAt(now);
  return t && t <= now;
}
[[noreturn]] static void timeCheckRestart() {
  const int64_t now = (int64_t)time(nullptr);
  logCare("time check");                          // compare with the quiet boot's: no need may change
  save::markDirty();                              // a fresh last-seen: the boot catch-up sees seconds
  save::flushIfDirty(millis(), pet);
  play_save::flushIfDirty();
  grove_save::flushIfDirty();
  s_powerRec = {POWER_REC_MAGIC, POWER_REC_TIME_CHECK, now, s_lastSyncUtc, now};
  Serial.printf("[power] time check: restart (last sync %.1f h ago)\n",
                s_lastSyncUtc ? (double)(now - s_lastSyncUtc) / 3600.0 : -1.0);
  Serial.flush();
  esp_restart();
}
// Once a minute (and on wake passes): log a check that waits for a lit screen, and one skipped at the wake time.
static void timeCheckPoll() {
  static int64_t s_postponed = 0;
  const int64_t now = (int64_t)time(nullptr);
  const int64_t t = timeCheckAt(now);
  if (t && t <= now) {
    if (s_postponed != t && s_idle.stage() != power::Stage::Dark) {
      s_postponed = t;
      Serial.println("[power] time check: postponed (screen lit)");
    }
  } else if (s_postponed) {
    s_postponed = 0;
    Serial.println("[power] time check: skipped tonight (lit until the wake time)");
  }
}

// --- the clock retry (a failed boot-time Wi-Fi/NTP with no kept clock) ---
// Wi-Fi only works before LVGL, so asking NTP again means the same quiet restart as the nightly check:
// only while dark (nobody is playing: Dark means idle), in Normal mode, with a network stored. The
// boot it makes stays dark. Backoff 1 h, 2 h, 4 h, then every 8 h after each boot (care::clockRetryDelayMs,
// the count in the RTC record; a power-on or a real sync starts it over), so it can never loop. The
// untouched time crosses the restart, so the offline nap (clock unknown) goes on instead of starting over.
// ONE predicate arms the dark timer and consumes it (an overdue offer it would not consume = a 1 Hz loop).
#ifdef POWER_TEST_CLOCK_RETRY_MS   // developer only: -DPOWER_TEST_CLOCK_RETRY_MS=60000 = a 1 min first retry (then 2, 4, 8 ...)
static const uint32_t CLOCK_RETRY_FIRST = POWER_TEST_CLOCK_RETRY_MS;
#else
static const uint32_t CLOCK_RETRY_FIRST = care::CLOCK_RETRY_FIRST_MS;
#endif
static uint32_t s_clockRetryAt = 0;   // millis() the next retry may run (0 = none: clock known, no network, offline build)
static void armClockRetry() {
  if (s_timeSynced || !settings::values().ssid[0]) return;
  const uint32_t d = care::clockRetryDelayMs(s_clockRetries, CLOCK_RETRY_FIRST);
  s_clockRetryAt = millis() + d;
  if (!s_clockRetryAt) s_clockRetryAt = 1;
  Serial.printf("[daynight] clock unknown: retry #%lu in %lu min (dark, quiet restart)\n",
                (unsigned long)s_clockRetries + 1, (unsigned long)(d / 60000));
}
static bool clockRetryArmed() {
  return s_clockRetryAt && !s_timeSynced && settings::values().ssid[0] && s_mode == Mode::Normal;
}
static bool clockRetryDue() { return clockRetryArmed() && (int32_t)(millis() - s_clockRetryAt) >= 0; }
[[noreturn]] static void clockRetryRestart() {
  logCare("clock retry");
  save::markDirty();                              // (last-seen stays 0: the clock is unknown)
  save::markLifeDirty();                          // egg warmth gathered in the dark is kept
  save::flushIfDirty(millis(), pet);
  play_save::flushIfDirty();
  grove_save::flushIfDirty();
  uint32_t untouched = millis() - s_lastInteract;
  if (untouched > NAP_AFTER_MS) untouched = NAP_AFTER_MS;   // enough to nap again at once; keeps int32 maths sane
  const uint32_t n = s_clockRetries < 0xFFFF ? s_clockRetries + 1 : s_clockRetries;   // counted BEFORE the join
  s_powerRec = {POWER_REC_MAGIC, POWER_REC_CLOCK_RETRY, 0, s_lastSyncUtc, s_lastCheckUtc, n, untouched};
  Serial.printf("[power] clock retry #%lu: restart (untouched %lu min)\n", (unsigned long)n, (unsigned long)(untouched / 60000));
  Serial.flush();
  esp_restart();
}

// The timer wake for the next dark sleep: the earliest moment that changes the world clock (or the red
// blink's next pulse, battery-awareness D5), + 1 s.
// Each candidate is guarded like the code that consumes it (chargeCare / refreshCareFlags), so an
// overdue one is applied on the next pass instead of re-arming. Recomputed from time() and the current
// UTC offset before every sleep. The nightly time check (TIME_CHECK_MIN) is one more.
enum class DarkTimer : uint8_t { None, Edge, OfflineNap, NapStart, NapEnd, TimeCheck, ClockRetry, Blink, BatteryCheck, Test };
static const char* const DARK_TIMER_NAME[] = {"none", "edge", "offline nap", "nap start", "nap end", "time check", "clock retry", "blink", "battery check", "test"};
static const uint64_t DARK_TIMER_MARGIN_US = 1000000ULL;   // 1 s past the moment: never wake just before it
static uint64_t darkTimerUs(DarkTimer& why) {
  uint64_t best = 0;
  why = DarkTimer::None;
  auto offer = [&](int64_t us, DarkTimer w) {
    if (us < 0) us = 0;                                     // overdue: wake at once (+ the margin), it applies then
    const uint64_t t = (uint64_t)us + DARK_TIMER_MARGIN_US; // never 0 (0 would mean "no timer": sleep across it)
    if (!best || t < best) { best = t; why = w; }
  };
  const uint32_t now = millis();
  if (s_timeSynced) {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    const int64_t edge = care::nextEdgeUtc(s_schedule, (int64_t)tv.tv_sec, tzOffsetMinutes());
    if (edge) offer((edge - (int64_t)tv.tv_sec) * 1000000LL - (int64_t)tv.tv_usec, DarkTimer::Edge);
    // A due check never gets here (powerDarkPoint restarts instead of sleeping): only a future one.
    const int64_t check = timeCheckAt((int64_t)tv.tv_sec);
    if (check > (int64_t)tv.tv_sec) offer((check - (int64_t)tv.tv_sec) * 1000000LL - (int64_t)tv.tv_usec, DarkTimer::TimeCheck);
  } else if (!pet.napping()) {   // with an egg on screen too: the herd naps (chargeCare)
    offer((int64_t)(int32_t)(s_lastInteract + NAP_AFTER_MS - now) * 1000LL, DarkTimer::OfflineNap);
  }
  if (clockRetryArmed()) offer((int64_t)(int32_t)(s_clockRetryAt - now) * 1000LL, DarkTimer::ClockRetry);   // also while napping
  if (pet.stageNapping() && s_napEndMs) offer((int64_t)(int32_t)(s_napEndMs - now) * 1000LL, DarkTimer::NapEnd);
  else if (napCountsInDark()) offer(((int64_t)napAwakeTargetMs() - (int64_t)s_napAwakeMs) * 1000LL, DarkTimer::NapStart);
  // The red blink (D5): the wake pass's battBlinkTick pulses it; a sooner reason wins and this is offered again.
  if (battBlinkAllowed()) offer((int64_t)(int32_t)(s_blinkNextAt - now) * 1000LL, DarkTimer::Blink);
  // Empty (D6): a wake every BATTERY_CHECK_MS after the last read, so a charging cell is noticed without a
  // tap. Every dark wake reads first, so an overdue offer is always consumed.
  if (s_battEmpty) offer((int64_t)(int32_t)(s_battLastAt + BATTERY_CHECK_MS - now) * 1000LL, DarkTimer::BatteryCheck);
#ifdef POWER_TEST_TIMER_MS
  // Developer only: a silent timer wake at least every N ms, so the dark path is checkable unattended.
  offer((int64_t)POWER_TEST_TIMER_MS * 1000LL - (int64_t)DARK_TIMER_MARGIN_US, DarkTimer::Test);
#endif
  return best;
}

static void saveAll() {
  save::markDirty();                  // D5 step 1: always save at the first dark entry...
  save::flushIfDirty(millis(), pet);  // ...(also the life blob when dirty); clears the flag for the re-entries
  play_save::flushIfDirty();
  grove_save::flushIfDirty();         // the powered-on counter + day clock (stars and credits were written at once)
}
static void enterDark() {
  saveAll();
  backlight(0);                       // LEDC duty 0: the pad stays low through light sleep
  display::sleep();                   // waits for a flush in progress, DISPOFF + SLPIN
  s_dark = true;
  logHeap("dark");
}

// Arm, sleep, disarm, classify (the spike's recipe, measurements.md section 5):
// - A bare gpio_wakeup_enable(36, LOW_LEVEL) turns the touch library's FALLING ISR into a level
//   interrupt: a finger still down at the wake storms it (20 001 ISR calls measured). So the pin's
//   CPU interrupt is disabled first, and NEGEDGE + the interrupt are restored after the wake.
// - The edge that woke the chip is lost (the ISR was off), so the library's isrWake is false and
//   ts.touched() would not even read the chip: force isrWake = true, then one pressure read. If
//   nobody touches, the library clears the flag itself. Done BEFORE the panel wake.
// - A wake pin already low at entry makes esp_light_sleep_start return ESP_ERR_SLEEP_REJECT with
//   cause UNDEFINED: that runs the same confirm, or a resting finger would loop enter -> reject.
static DarkWake darkSleep() {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  gpio_intr_disable((gpio_num_t)XPT2046_IRQ);
  gpio_intr_disable(GPIO_NUM_0);                      // (BOOT has no ISR: grownups reads its level)
  gpio_wakeup_enable((gpio_num_t)XPT2046_IRQ, GPIO_INTR_LOW_LEVEL);
  gpio_wakeup_enable(GPIO_NUM_0, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  DarkTimer why;
  const uint64_t timerUs = darkTimerUs(why);
  if (timerUs) esp_sleep_enable_timer_wakeup(timerUs);
  {                                                   // log the timer when it changes (not every unconfirmed lap)
    static DarkTimer s_loggedWhy = DarkTimer::None;
    static uint32_t s_loggedAt = 0;                   // millis() the logged timer fires at
    const uint32_t at = millis() + (uint32_t)(timerUs / 1000ULL);
    if (why != s_loggedWhy || (int32_t)(at - s_loggedAt) > 2000 || (int32_t)(s_loggedAt - at) > 2000) {
      s_loggedWhy = why;
      s_loggedAt = at;
      if (why == DarkTimer::None) Serial.println("[power] timer none (touch / BOOT only)");
      else Serial.printf("[power] timer %llus (%s)\n", (unsigned long long)(timerUs / 1000000ULL), DARK_TIMER_NAME[(int)why]);
    }
  }
  s_darkSleeps++;
  Serial.flush();                                    // D5 step 2: the UART stops in light sleep
  const uint32_t t0 = millis();
  const esp_err_t err = esp_light_sleep_start();
  const int io0 = gpio_get_level(GPIO_NUM_0);
  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  gpio_wakeup_disable((gpio_num_t)XPT2046_IRQ);
  gpio_wakeup_disable(GPIO_NUM_0);
  gpio_set_intr_type(GPIO_NUM_0, GPIO_INTR_DISABLE);
  gpio_set_intr_type((gpio_num_t)XPT2046_IRQ, GPIO_INTR_NEGEDGE);   // wakeup_disable does not restore it
  gpio_intr_enable((gpio_num_t)XPT2046_IRQ);
  const uint32_t gap = millis() - t0;               // millis() (esp_timer) is corrected across light sleep

  DarkWake w;
  if (err == ESP_OK && cause == ESP_SLEEP_WAKEUP_TIMER) {
    w = DarkWake::Timer;
  } else {                                          // GPIO, or a rejected sleep (a pin already low)
    ts.isrWake = true;                              // public member: the waking edge was not delivered
    if (ts.touched()) w = DarkWake::Touch;
    else if (io0 == 0 || digitalRead(0) == LOW) w = DarkWake::Boot;
    else w = DarkWake::Unconfirmed;
  }
#ifdef DEBUG_KEYS
  if (w == DarkWake::Boot && s_dbgBootIsTouch) {   // '5': the shortest waking tap, for the reveal's check (D13)
    s_dbgBootIsTouch = false;
    w = DarkWake::Touch;
    grownups::markWakePress();                    // still BOOT's press: its release must not sleep (setup-deep-sleep D5)
    Serial.println("[power] DEBUG: this BOOT wake counts as a waking tap");
  }
#endif
  if (w == DarkWake::Unconfirmed) {
    s_unconfirmed++;
    // A sub-threshold press holding PENIRQ low rejects every sleep: log at most once a second.
    if (s_unconfirmed == 1 || millis() - s_unconfLogAt >= 1000) {
      s_unconfLogAt = millis();
      Serial.printf("[power] wake unconfirmed gap=%lums heap=%u count=%lu%s\n", (unsigned long)gap,
                    (unsigned)ESP.getFreeHeap(), (unsigned long)s_unconfirmed, err != ESP_OK ? " (sleep rejected)" : "");
    }
  } else {
    Serial.printf("[power] wake %s gap=%lums heap=%u sleep#%lu%s\n", DARK_WAKE_NAME[(int)w], (unsigned long)gap,
                  (unsigned)ESP.getFreeHeap(), (unsigned long)s_darkSleeps, err != ESP_OK ? " (sleep rejected)" : "");
  }
  return w;
}

// --- the dark stop (battery-awareness D6, setup-deep-sleep D6) ---
// Step 1, at a lit loop top: close whatever is open through its cancel path (a game counts nothing), as
// the idle chain closes the picker / keypad. The rest of that pass runs as usual, so its lv_timer_handler
// deletes the picker / keypad panels (async) before anything goes dark. The finger that was down is
// swallowed. Step 2 is at the next loop top (powerDarkPoint).
static void darkStopClose() {
  const bool empty = s_darkStopWhy == DarkWhy::Empty;
  s_darkStop = DarkStop::Dark;
  if (empty) Serial.println("[battery] empty: stop");
  if (s_mode != Mode::Normal) {
    s_gameNoResult = true;
    setMode(Mode::Normal);                        // bath::stop / bedtime::close / gameFinish (no result)
    s_gameNoResult = false;
  }
  if (s_pickerOpen || namepad::isOpen()) powerCancelModals(empty ? "empty" : "boot");
  s_swallowTouch = true;                          // LVGL sees RELEASED until the finger lifts: nothing acts
  s_swallowUpAt = 0;
  s_touchDown = false;
}

// The pet's grownups::Hooks::sleep (setup-deep-sleep D5/D6): a short BOOT press, lit, goes dark through the
// dark stop. Called from grownups::poll mid-loop, so it only latches; powerDarkPoint applies it.
static void sleepFromBoot() {
  if (kNoSleep) { Serial.println("[boot] short press: sleep skipped (POWER_NO_SLEEP)"); return; }
  if (s_dark || s_darkStop != DarkStop::None) {
    Serial.printf("[boot] short press: ignored (%s)\n", s_dark ? "dark" : "stop pending");
    return;
  }
  Serial.println("[boot] short press: sleep");
  s_darkStop = DarkStop::Close;
  s_darkStopWhy = DarkWhy::Boot;
}

// The charge-me screen: the 64 px plug and "Laad me op!" on a cream panel on lv_layer_top() (like the
// grown-ups' panels), built here and deleted here. It is static, so ONE lv_refr_now draws it; then the one
// backlight write of this path, and a blocking hold of CHARGE_ME_MS that also lasts until the finger and BOOT
// are up (so the press that asked for it cannot wake the next sleep at once), at most CHARGE_ME_MAX_MS.
// Nothing else runs meanwhile: no lv_timer_handler (no touchRead, no widget event), no care tick (the next
// pass charges the gap). Called only at the loop top (powerDarkPoint), lit or with the panel asleep; the
// caller puts the panel back to sleep. Nothing is kept: the panel is deleted at once (synchronously).
static const uint32_t CHARGE_ME_MS = 4000, CHARGE_ME_MAX_MS = 10000;
static void showChargeMe() {
  s_chargeMeDue = false;
  const uint32_t t0 = millis();
  const bool asleep = display::asleep();
  display::wake();                                // SLPOUT (no-op when lit)
  lv_obj_t* scene = ui::sceneRoot();
  const bool sceneShown = !lv_obj_is_hidden(scene);
  draw::show(scene, false);                       // covered anyway: one cheap frame instead of the whole scene
  lv_obj_t* p = draw::obj(lv_layer_top(), 0, 0, SCR_W, SCR_H);
  lv_obj_add_style(p, &theme::pickerPanel, 0);    // cream panel, ink text (theme colours)
  lv_obj_t* img = lv_image_create(p);
  lv_image_set_src(img, &icon_plug_big);
  lv_obj_align(img, LV_ALIGN_CENTER, 0, -26);
  lv_obj_t* l = lv_label_create(p);
  lv_label_set_text(l, tr(TextId::ChargeMe));
  lv_obj_set_style_text_font(l, theme::font20(), 0);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, 34);
  lv_refr_now(nullptr);                           // the frame first...
  if (asleep) display::on();                      // ...DISPON once the panel has settled...
  backlight(BL_FULL);                             // ...then the light (the one write of this path)
  Serial.printf("[battery] charge me: shown (%lu ms to light)\n", (unsigned long)(millis() - t0));
  const uint32_t lit = millis();
  uint32_t upAt = 0;
  for (;;) {
    const uint32_t now = millis();
    int x, y;
    const bool held = touchPoint(x, y) || digitalRead(0) == LOW;
    if (held) upAt = 0;
    else if (!upAt) upAt = now ? now : 1;
    if (now - lit >= CHARGE_ME_MS && upAt && now - upAt >= SWALLOW_RELEASE_MS) break;
    if (now - lit >= CHARGE_ME_MAX_MS) break;
    delay(20);
  }
  lv_obj_delete(p);
  p = img = l = nullptr;
  if (sceneShown) draw::show(scene, true);
  grownups::forgetPress();                        // BOOT went up unpolled: no stale held press at the next wake
  Serial.printf("[battery] charge me: %lu ms\n", (unsigned long)(millis() - lit));
}

// The top of loop() (see above). Returns after a wake, lit or silent.
static void powerDarkPoint() {
  if (s_darkStop != DarkStop::None && !s_dark) {    // the dark stop (D6), at a lit loop top
    if (s_darkStop == DarkStop::Close) { darkStopClose(); return; }
    // Step 2: forced Dark (as a dark boot: no edge, no dim write), then the dark entry below charges, refreshes
    // (an edge cannot light when empty), shows the charge-me screen outside the night (Empty only), saves and sleeps.
    s_darkStop = DarkStop::None;
    s_swallowTouch = s_holdTouch = false;           // (the charge-me hold waits for the finger instead)
    if (s_darkStopWhy == DarkWhy::Empty) {
      s_chargeMeDue = !pet.night();
      if (!s_chargeMeDue) Serial.println("[battery] empty at night: no charge-me screen");
    } else {
      Serial.println("[power] dark (boot)");       // (setup-deep-sleep D7; startDark reports no stage change)
    }
    s_idle.startDark(millis());
  }
  if (s_idle.stage() == power::Stage::Dark) {
    battLedOff();                                   // D5: a lit blink pulse ends here; the pads keep their level asleep
    if (!s_dark) {
      // The flags must be fresh before the timer is armed: the 60 s throttle may still hold an edge
      // crossed in the last minute (dark at 20:00:05, refreshed at 19:59:10 = a night charged as day).
      const uint32_t t = millis();
      chargeCare(t);                                // charge, THEN refresh (D7)
#if !DAYNIGHT_DEMO
      if (refreshCareFlags()) {                     // a lighting edge just passed: start over, lit
        lightForEdge(t);
        if (s_idle.stage() != power::Stage::Dark) return;   // (empty: it stays dark, battery-awareness D6)
      }
#endif
      if (s_chargeMeDue) {                          // the empty stop (D6): save first, then the screen (still lit),
        saveAll();                                  // then dark (enterDark saves once more)
        showChargeMe();
      }
      enterDark();
    } else {
      save::flushIfDirty(millis(), pet);            // D7 "save, then sleep" on every silent re-entry, when dirty
      play_save::flushIfDirty();
      grove_save::tick(millis());                   // the grove's minute counter: still <= once / 15 min
      if (s_chargeMeDue) {                          // empty (D6): a tap / BOOT asked, or a lit boot: the screen,
        showChargeMe();                             // then dark again (the wake pass already charged the gap)
        backlight(0);
        display::sleep();
      }
    }
    if (timeCheckDue()) timeCheckRestart();         // D8: dark, clock known, due tonight: the quiet restart
    if (clockRetryDue()) clockRetryRestart();       // dark, clock unknown, network stored: ask NTP again (quiet restart)
    const DarkWake w = darkSleep();
    // The waking BOOT press must not sleep again on its release (setup-deep-sleep D5): marked now, while it is
    // still down and before the empty early return, so the press that asked for "charge me" is covered too.
    if (w == DarkWake::Boot) grownups::markWakePress();
    // The battery first, on every wake (D2): nothing is lit yet and Wi-Fi is off (a time check or clock
    // retry restarts only at the next dark point). A sleep that a resting finger keeps rejecting loops
    // here: its unconfirmed laps read at most once a second.
    // Empty (D6): a tap or BOOT reads a whole run, so a charged cell is seen at once and lights normally.
    const bool asked = w == DarkWake::Touch || w == DarkWake::Boot;
    if (asked && s_battEmpty) readBattery(battery::RUN_READINGS);
    else if (w != DarkWake::Unconfirmed || millis() - s_battLastAt >= 1000) readBattery();
    s_wakePass = true;                              // the pass below charges the gap, then refreshes flags + life
    const uint32_t now = millis();
    bool lit = false;
    if (asked && s_battEmpty) {                     // still empty: the charge-me screen at the next loop top,
      s_chargeMeDue = true;                         // after this dark pass charged the gap; no room, no light,
      Serial.println("[battery] empty: charge-me screen (asked)");   // the press does nothing else
      return;
    }
    switch (w) {
      case DarkWake::Touch:                         // only a wake from Dark swallows (Dozing/Dimmed taps act)
        s_swallowTouch = true;
        s_swallowUpAt = 0;
        s_lastInteract = now;
        s_idle.activity(now);
        lit = true;
        break;
      case DarkWake::Boot:                          // grownups::poll sees the press (hint / 3 s hold) from here
        s_lastInteract = now;
        s_idle.activity(now);
        lit = true;
        break;
      case DarkWake::Timer:                         // silent here: the pass decides from the flags (refreshCareFlags)
        break;
      case DarkWake::Unconfirmed:                   // silent (D6): the pass charges the gap, then dark again
        break;
    }
    if (lit) display::wake();                       // SLPOUT now: its 120 ms settle overlaps the dark pass
  } else if (s_dark) {
    if (s_battEmpty) {                              // safety net (D6): while empty only showChargeMe lights
      s_idle.startDark(millis());
      Serial.println("[battery] empty: stays dark");
      return;
    }
    const uint32_t t0 = millis();
    s_dark = false;
    wakeRoom();                                     // the room that fits, before the first lit frame (grove-and-rooms D8)
    display::wake();                                // (no-op when the wake above already sent SLPOUT)
    lv_obj_invalidate(lv_screen_active());          // the panel still holds the pre-sleep frame
    lv_refr_now(nullptr);                           // draw the current scene first...
    display::on();                                  // ...DISPON once the panel has settled...
    backlight(s_dimmed ? BL_DIM : BL_FULL);         // ...and only then light it (no stale-frame flash)
    Serial.printf("[power] lit in %lums\n", (unsigned long)(millis() - t0));
  }
}

// lv_timer_handler, except while dark: nothing is rendered to a sleeping panel and touchRead does
// not run (the pass after a wake only charges the gap; leaveDark refreshes the whole screen).
static void lvglPass() {
  if (!s_dark) lv_timer_handler();
}

// The rooms (grove-and-rooms): the hook every room change calls (rooms::go, synchronously). The scenery and
// the season's drift follow the Grove (D6); the bar shows the new room's page (D3).
static void barSync();
static void onRoomChange(int from, int to) {
  Serial.printf("[rooms] %d -> %d\n", from, to);
  ui::roomChanged(from, to);
  barSync();
}

#ifdef DEBUG_KEYS
// A synthetic finger (DEBUG_KEYS '<' '>' '|'): touchRead reports a press at (x, y) until the deadline,
// then one release, so a tap runs LVGL's real pointer path (hit search, PRESSED, CLICKED).
static int s_dbgTapX = 0, s_dbgTapY = 0;
static uint32_t s_dbgTapUntil = 0;
static bool s_dbgTapUp = false;
static bool s_dbgTouchDown = false;   // the synthetic finger is down (the reveal counts it as the child's touch)
static void dbgTap(int x, int y) {
  s_dbgTapX = x; s_dbgTapY = y;
  s_dbgTapUntil = millis() + 120;
  s_dbgTapUp = false;
  Serial.printf("[rooms] synthetic tap at %d,%d\n", x, y);
}
// DEBUG_KEYS '$' (the picker open): the bottom row's boxes in screen pixels (layout updated first: flex is lazy),
// LVGL's hit search at the battery icon's centre (the panel absorbing it is the pass), then a synthetic tap there.
static void dbgPickerRow() {
  if (!s_pkBatt) return;
  lv_obj_t* row = lv_obj_get_parent(s_pkBatt);
  lv_obj_update_layout(row);
  lv_area_t a;
  lv_obj_get_coords(row, &a);
  Serial.printf("[picker] row x %d..%d (%d px of %d), y %d..%d\n", (int)a.x1, (int)a.x2, (int)lv_area_get_width(&a), (int)SCR_W, (int)a.y1, (int)a.y2);
  static const char* const NAME[] = {"back", "more", "gear", "battery"};
  for (uint32_t i = 0; i < lv_obj_get_child_count(row) && i < 4; i++) {
    lv_obj_t* o = lv_obj_get_child(row, (int32_t)i);
    lv_obj_get_coords(o, &a);
    Serial.printf("[picker] row %s: x %d..%d (%d wide) y %d..%d%s\n", NAME[i], (int)a.x1, (int)a.x2, (int)lv_area_get_width(&a), (int)a.y1, (int)a.y2,
                  lv_obj_is_hidden(o) ? " (hidden)" : "");
  }
  lv_obj_get_coords(s_pkBatt, &a);
  for (uint32_t i = 0; i < lv_obj_get_child_count(s_pkBatt) && i < 3; i++) {
    static const char* const PART[] = {"outline", "tip", "fill"};
    lv_area_t p;
    lv_obj_get_coords(lv_obj_get_child(s_pkBatt, (int32_t)i), &p);
    Serial.printf("[picker] battery %s: x %d..%d y %d..%d (box centre y %d, clickable %d)\n", PART[i], (int)p.x1, (int)p.x2, (int)p.y1, (int)p.y2,
                  (int)((a.y1 + a.y2) / 2), (int)lv_obj_has_flag(lv_obj_get_child(s_pkBatt, (int32_t)i), LV_OBJ_FLAG_CLICKABLE));
  }
  lv_point_t pt = {(int32_t)((a.x1 + a.x2) / 2), (int32_t)((a.y1 + a.y2) / 2)};
  lv_obj_t* hit = lv_indev_search_obj(lv_layer_top(), &pt);
  Serial.printf("[picker] hit search at %d,%d: %s (battery box clickable %d)\n", (int)pt.x, (int)pt.y,
                hit == s_pk ? "the picker's panel (it absorbs the tap)" : hit == s_pkBatt ? "the battery box" : hit ? "another object" : "nothing",
                (int)lv_obj_has_flag(s_pkBatt, LV_OBJ_FLAG_CLICKABLE));
  dbgTap(pt.x, pt.y);
}
// DEBUG_KEYS '#' then '1'..'6': a synthetic tap on the n-th button of the page shown now (left to right).
static bool s_dbgBarKey = false;
static void dbgBarTap(int nth) {
  uint8_t ids[actionbar::MAX_PER_PAGE];
  const int n = actionbar::idsOnPage(actionbar::page(), ids, actionbar::MAX_PER_PAGE);
  const Rect r = nth >= 1 && nth <= n ? actionbar::hitRect(ids[nth - 1]) : Rect{0, 0, 0, 0};
  if (!r.w) { Serial.printf("[bar] debug tap %d: no such button shown (page %d has %d)\n", nth, actionbar::page(), n); return; }
  Serial.printf("[bar] debug tap %d: id %u, box %d,%d %dx%d\n", nth, (unsigned)ids[nth - 1], r.x, r.y, r.w, r.h);
  dbgTap(r.x + r.w / 2, r.y + r.h / 2);
}
#endif

static void holdTouch() {
  s_holdTouch = true;
  s_swallowUpAt = 0;
  s_touchDown = false;
}

static void touchRead(lv_indev_t*, lv_indev_data_t* d) {
#ifdef DEBUG_KEYS
  if (s_dbgTapUntil) {
    d->point.x = s_dbgTapX;
    d->point.y = s_dbgTapY;
    if ((int32_t)(millis() - s_dbgTapUntil) < 0) { d->state = LV_INDEV_STATE_PRESSED; s_dbgTouchDown = true; return; }
    s_dbgTouchDown = false;
    d->state = LV_INDEV_STATE_RELEASED;   // one release report, then back to the panel
    if (s_dbgTapUp) s_dbgTapUntil = 0;
    s_dbgTapUp = true;
    return;
  }
#endif
  // The tap that woke a dark screen (D6) only wakes; a touch that opened or closed a covering screen (safer-choices
  // D3) has done its work. LVGL sees it lift now, and nothing more until it has really lifted.
  if (s_swallowTouch || s_holdTouch) {
    int x, y;
    const uint32_t now = millis();
    if (touchPoint(x, y)) {
      s_swallowUpAt = 0;
      powerActivity();                  // a resting finger keeps the screen lit, as any finger does
    } else if (!s_swallowUpAt) {
      s_swallowUpAt = now ? now : 1;
    } else if (now - s_swallowUpAt >= SWALLOW_RELEASE_MS) {
      if (s_swallowTouch) Serial.println("[power] wake tap released");
      s_swallowTouch = s_holdTouch = false;
    }
    s_touchDown = false;                // the name's hold, bath, games, pethit, party: none of them see it
    d->point.x = s_tx;
    d->point.y = s_ty;
    d->state = LV_INDEV_STATE_RELEASED;
    return;
  }
  s_touchDown = touchPoint(s_tx, s_ty);
  if (s_touchDown) {
    powerActivity();
    if (pet.napping()) { pet.setNap(false); s_herd.setNap(false); Serial.println("[care] nap over (touch)"); }
    wakeFromStageNap("touch");
  }
  if (!s_touchDown && s_lightsOutPending) lightsOut();   // BED tap released: lights out
  d->point.x = s_tx;
  d->point.y = s_ty;
  d->state = s_touchDown ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// --- the grove: the daily care stars and the good-care day (grove-and-rooms D10, D12, D13; grove-steady-care) ---
// The rules are core/grove (pure); the record is io/grove_save. main feeds ONE day number
// (grove_save::today: the calendar's grove day, which changes at grove::dayStart(wake time), 03:00 by
// default, while the clock is known; else whole days of powered-on time from the last known day; it never
// steps back), scores the active animal at boot, at the wake transition, on activation and whenever that day
// changes, and counts a star at the care points (careStar). Only the active animal's state changes. The
// Grove page's star bar shows its count of today.
static uint16_t  s_groveDay = 0;          // the day last fed (0 = not yet): a change scores + redraws
static lv_obj_t* s_starsObj = nullptr;
static const char* const CARE_NAME[grove::CARE_KINDS] = {"meal", "drink", "play", "bath", "tuck-in"};

// Local minutes since the epoch (UTC + the zone offset); 0 while the clock is unknown.
static int64_t groveLocalMin() {
  return s_timeSynced ? ((int64_t)time(nullptr) + (int64_t)tzOffsetMinutes() * 60) / 60 : 0;
}

static uint16_t groveToday() {
  return grove_save::today(s_timeSynced, groveLocalMin(), grove::dayStart(s_schedule.wakeMin));
}

// Score the active animal's open day (only a day that is over, had GOOD_DAY_STARS stars and was never
// credited counts), save a credit at once, and show its stars of today. `why`: boot, wake, swap, day.
static void groveScore(const char* why) {
  const int slot = activeSpeciesIndex();
  const uint16_t today = groveToday();
  s_groveDay = today;
  const bool credited = grove::score(grove_save::rec(slot), today);
  if (credited) grove_save::writeNow();
  grove_save::log(slot, today, credited ? "credited" : why);
  stars::set(grove::countToday(grove_save::rec(slot), today));
}

// --- the day's surprise (fresh-days-and-wardrobe D1, D4, D5; daily-surprises) ---
// The rules are core/today (pure); the record is io/today_save. The day is the grove day (groveToday: 03:00 to
// 03:00, the powered-on count without a clock, never steps back). The active animal's day is rolled over and
// its scene and idea fixed the first time that day is seen: lit (a dark timer wake is nobody looking), hatched
// and named (an egg or an unnamed pet has no surprise). Polled from loop() at most once a second, so boot, a
// swap, the naming and the day change need no call sites of their own. Today's idea shows in the thought
// bubble (bubbleTick) and comes true at the care sites (todayNote); the visitor comes to the Grove (visitorTick);
// the weather: story 8.
//
// Which surprise pictures exist: a visitor or an idea without one is never picked (design Risks: the code
// ships before the art). The idea pictures are anim::ideaPicture, the visitors' visitor_view::icon (each one
// table with the simulator).
static uint8_t visitorIconMask() {
  uint8_t m = 0;
  for (int v = 1; v <= today::VISITOR_COUNT; v++) if (visitor_view::hasIcon((today::Scene)v)) m |= today::visitorBit((today::Scene)v);
  return m;
}

// The active animal's world's visitors (D4, Biome::visitors; 0 = all six).
static uint8_t biomeVisitors() {
  const Biome* b = activeSpecies().biome;
  return b && b->visitors ? (uint8_t)(b->visitors & today::ALL_VISITORS) : today::ALL_VISITORS;
}

static uint8_t ideaIconMask() {
  uint8_t m = 0;
  for (int i = 1; i <= today::IDEA_MAX; i++) if (anim::ideaPicture((today::Idea)i)) m |= today::ideaBit((today::Idea)i);
  return m;
}

// The ideas the active animal may have today (D5): what it can do now (a visit only once that unlock shows)
// and has a picture. todayLook fixes the day's idea from it; the '(' debug key cycles through it.
static uint8_t ideasAllowed(int slot) {
  const uint16_t goodDays = grove_save::rec(slot).goodDays;
  return today::ideaMask(grove::shows(grove::UNLOCK_POND, goodDays), grove::shows(grove::UNLOCK_SWING, goodDays),
                         grove::shows(grove::UNLOCK_TREEHOUSE, goodDays)) & ideaIconMask();
}

static uint32_t s_todayNextAt = 0;

// The kept forecast while it covers this moment (real-weather D8), else nullptr: no home town, run out, or no clock.
static const forecast::Forecast* forecastNow() {
#ifndef WEATHER_FAKE
  if (!s_timeSynced) return nullptr;
#endif
  const forecast::Forecast* f = weather::current();
  return f && forecast::covers(*f, time(nullptr)) ? f : nullptr;
}

// `force`: now, not at most once a second (the '&' debug key).
static void todayLook(uint32_t now, bool force) {
  if (!force && (int32_t)(now - s_todayNextAt) < 0) return;
  s_todayNextAt = now + 1000;
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS) return;
  const life::LifeRec& lr = activeLife();
  if (lr.kind != (uint8_t)life::Kind::Hatched || !life::named(lr)) {
    if (force) Serial.printf("[today] %s: no surprise (not hatched and named)\n", activeSpecies().name);
    return;
  }
  today::TodayRec& r = today_save::rec(slot);
  const uint16_t day = groveToday();
  if (r.scene && day <= r.day) return;            // fixed, and the same open day
  const uint8_t visitors = biomeVisitors() & visitorIconMask();
  const uint8_t ideas = ideasAllowed(slot);
  const uint16_t before = r.day;
  const bool real = forecastNow() != nullptr;      // then the weather has its own layer, and the day's surprise is a visitor
  if (!today::look(r, day, (uint8_t)slot, today::sceneMask(visitors, !real), ideas, real ? 2 : 3)) return;
  today_save::commit();
  char why[32];
  if (before && before != r.day) snprintf(why, sizeof(why), "roll-over from day %u", (unsigned)before);
  else snprintf(why, sizeof(why), "first look");   // a fresh record, or the open day not fixed yet
  today_save::log(slot, why);
}

// Today's idea while it may still show (D5, visual-feedback "Happy daydreams"): the active hatched, named
// animal's fixed, open day (as todayLook's test; between a roll-over and the fix `idea` is yesterday's), not
// done yet, and with a picture. None otherwise.
static today::Idea ideaDue() {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS) return today::Idea::None;
  const life::LifeRec& lr = activeLife();
  if (lr.kind != (uint8_t)life::Kind::Hatched || !life::named(lr)) return today::Idea::None;
  const today::TodayRec& r = today_save::rec(slot);
  if (!r.scene || (r.flags & today::FLAG_DONE) || groveToday() > r.day) return today::Idea::None;
  const today::Idea i = (today::Idea)r.idea;
  return anim::ideaPicture(i) ? i : today::Idea::None;
}

// The room where an idea can happen (daily-surprises "Today's idea"): a visit in the Grove, a book in the
// Bedroom, Catch and Memory in the Games corner, a bath in the Bathroom; -1 for a cuddle (it stays).
static int ideaRoom(today::Idea i) {
  switch (i) {
    case today::Idea::Pond: case today::Idea::Swing: case today::Idea::Treehouse: return rooms::GROVE;
    case today::Idea::Book:   return rooms::BEDROOM;
    case today::Idea::Catch: case today::Idea::Memory: return rooms::GAMES;
    case today::Idea::Bath:   return rooms::BATHROOM;
    default:                  return -1;
  }
}

// The idea came true (D5, daily-surprises "An idea comes true", "A present every 7 ideas"): the saves happen at
// the care site, the reaction plays later from ideaJoyTick, once the care's own animation, trick and banners
// are over (a visit owns the trick overlay, a game or a book ends in its banner and a trick, the bath in its
// clean-up), so the dance never fights them and the banner queue (3) is empty when the two banners go in.
// A care present (D10, carePresent) shares it: alone, it is only the present's banner and pop; with an idea
// that came true at the same care, the one present banner follows the happy one and the newest piece pops on.
struct IdeaJoy {
  bool pending = false;
  bool happy = false;                      // today's idea came true (hearts, dance, happy banner); false = a care present only
  uint8_t phase = 0;                       // 0 = waiting for the pet; 1 = the present's banner is next or shows, the pop waits
  int8_t slot = -1;                        // the animal it belongs to (a swap drops the show, not the saves)
  uint32_t since = 0;
  life::Piece piece = life::Piece::None;   // the newest piece this one brought (None = no present)
};
static IdeaJoy s_ideaJoy;
static const uint32_t IDEA_JOY_WAIT_MS = 60000;   // a pet that stays busy or asleep this long: no dance (the saves stand;
                                                  // a present left becomes a care present: its banner and pop wait)

// At each care site that can make an idea come true (unlock visit, counted book, a game with >= 1 catch or
// pair, a finished bath, a cuddle of >= 3 beats). On a match, once a day: FLAG_DONE (the day's highlight,
// highlightOf) saved, then ideasDone + 1 in the wardrobe, and when that brings an idea piece, `worn` = it,
// saved. The care itself is untouched (no star, point or need).
static void todayNote(today::CareEvent e) {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS || s_eggOn) return;
  const life::LifeRec& lr = activeLife();
  if (lr.kind != (uint8_t)life::Kind::Hatched || !life::named(lr)) return;
  const uint32_t now = millis();
  today::TodayRec& r = today_save::rec(slot);
  if (!r.scene || groveToday() > r.day) todayLook(now, true);   // a day change the 1 s poll has not seen yet
  if (!r.scene || (r.flags & today::FLAG_DONE) || !today::ideaMatches((today::Idea)r.idea, e)) return;
  r.flags |= today::FLAG_DONE;
  today_save::commit();
  life::WardrobeRec& w = activeWardrobe();
  const life::WardrobeRec before = w;
  if (w.ideasDone < 0xFFFF) w.ideasDone++;
  const life::Piece given = life::newestGiven(lr.gifts, lr.gifts, before, w);   // an idea piece every 7th
  if (given != life::Piece::None) w.worn = (uint8_t)given;
  wardrobe_save::commit();
  Serial.printf("[today] %s idea %s came true: ideas %u%s\n", activeSpecies().name, today::ideaName(r.idea),
                (unsigned)w.ideasDone, given != life::Piece::None ? ", a present" : "");
  today_save::log(slot, "idea done");
  wardrobe_save::log(slot, lr.gifts, "idea");
  // A care present from this same care (careNote runs first) or one still waiting: one present banner for both.
  const life::Piece carried = s_ideaJoy.pending && s_ideaJoy.slot == slot ? s_ideaJoy.piece : life::Piece::None;
  s_ideaJoy = IdeaJoy();
  s_ideaJoy.pending = true;
  s_ideaJoy.happy = true;
  s_ideaJoy.slot = (int8_t)slot;
  s_ideaJoy.since = now;
  s_ideaJoy.piece = given != life::Piece::None ? given : carried;
}

// An accessory earned by grown-up care (D10): saved and worn already (carePractice). Its banner and pop wait,
// like the idea's, until the care's own animation is over and the pet is free. One already waiting for this
// animal (an idea reaction or another present) takes it: its single present banner pops on the newest piece.
static void carePresent(int slot, life::Piece p) {
  IdeaJoy& j = s_ideaJoy;
  if (j.pending && j.slot == slot) { j.piece = p; return; }
  j = IdeaJoy();
  j.pending = true;
  j.slot = (int8_t)slot;
  j.since = millis();
  j.piece = p;
}

static bool ideaJoyBusy() { return s_ideaJoy.pending; }


// The Grove's bar is on screen (page shown, bar visible, scene not covered).
static bool groveBarShown() { return s_starsObj && !lv_obj_has_flag(s_starsObj, LV_OBJ_FLAG_HIDDEN) && !s_pickerOpen; }

// A care action for the active animal (grove-steady-care D2-D4; hooks: a taken meal or drink, a quick play /
// kick / grove visit / counted game / cuddle session, a completed bath, a tuck-in). needBefore is the meter the
// care fills, read before the care changed it; firstTuck is !pet.tucked() read before tuckIn() (tuck-in only).
// A star needs: hatched, the care counts (the meter was not green; the night's first tuck-in, not in the early
// morning while the clock is known), and its kind earned none in the last hour (s_pacing). A star pops from the
// pet in whatever room (fx, like the care sparkles) and, with the Grove's bar shown, sparkles the newest gold
// star. Saved at once when anything changed (a star, a new day, a credit). A care that earns nothing still
// happens in full; the log names why.
#ifdef DEBUG_KEYS
static bool s_dbgNoStar = false;   // '~9': no star is earned (RAM only), so a test can play on an animal without crediting a day
#endif
static void careStar(grove::Care k, uint8_t needBefore, bool firstTuck = false) {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS || k >= grove::CARE_KINDS) return;
  if (activeLife().kind != (uint8_t)life::Kind::Hatched) return;
  const char* name = CARE_NAME[k];
#ifdef DEBUG_KEYS
  if (s_dbgNoStar) { Serial.printf("[grove] %s: DEBUG no-star mode, no star\n", name); return; }
#endif
  if (!grove::counts(k, needBefore, firstTuck)) {
    if (k == grove::CARE_TUCK) Serial.printf("[grove] %s: not the first tonight, no star\n", name);
    else Serial.printf("[grove] %s: green (%u), no star\n", name, (unsigned)needBefore);
    return;
  }
  if (k == grove::CARE_TUCK && s_timeSynced) {   // no bedtime star from the day change to the wake time (D2)
    const int nowMin = (int)(((groveLocalMin() % 1440) + 1440) % 1440);
    if (!grove::bedStarCounts(nowMin, grove::dayStart(s_schedule.wakeMin), s_schedule.wakeMin)) {
      Serial.printf("[grove] %s: early morning (%02d:%02d), no star\n", name, nowMin / 60, nowMin % 60);
      return;
    }
  }
  const uint32_t nowMs = millis();
  grove::Pacing& p = s_pacing[slot];
  if (grove::paced(p, k, nowMs)) { Serial.printf("[grove] %s: paced, no star\n", name); return; }
  grove::GroveState& g = grove_save::rec(slot);
  const uint16_t today = groveToday();
  s_groveDay = today;
  const uint16_t goodBefore = g.goodDays;
  const bool added = grove::earn(g, today);
  const bool credited = g.goodDays != goodBefore;
  if (added) grove::mark(p, k, nowMs);            // only a star moves the hour on (D3)
  if (added || credited) grove_save::writeNow();
  stars::set(grove::countToday(g, today));        // before sparkle: it twinkles the newest gold star
  if (!added) { Serial.printf("[grove] %s: %u stars already today, no star\n", name, (unsigned)grove::MAX_STARS); return; }
  const bool sparkle = groveBarShown();
  int hx, hy, hw;
  if (headForFx(hx, hy, hw)) fx::burst(fx::Particle::Star, hx, hy - 4, 3, 26, fx::Motion::Up);
  if (sparkle) stars::sparkle(nowMs);
  Serial.printf("[grove] star %s: %s\n", name, sparkle ? "earned, pop + slot sparkle" : "earned, pop");
  grove_save::log(slot, today, credited ? "credited, then star" : "star");
}

// The heart meters' rooms (hud order: 0 tummy, 1 drink, 2 fun, 3 clean): the meter taps (D7) and the star bar.
static const char* const METER_NAME[4] = {"tummy", "drink", "fun", "clean"};
static const uint8_t METER_ROOM[4] = {rooms::KITCHEN, rooms::KITCHEN, rooms::GAMES, rooms::BATHROOM};

// The room for what the pet needs most now (world-rooms "Stars lead to their room"): the Bedroom in the night
// window while not tucked in; else the room of the lowest meter below LOW_NEED (ties in meter order: tummy,
// drink, fun, clean); else -1 (nothing needed). `what` names it for the log.
static int neededRoom(const char*& what) {
  what = "nothing";
  if (pet.night() && !pet.tucked()) { what = "bedtime"; return rooms::BEDROOM; }
  const uint8_t v[4] = {pet.hunger(), pet.thirst(), pet.fun(), pet.hygiene()};
  int low = -1;
  for (int i = 0; i < 4; i++)
    if (v[i] < grove::LOW_NEED && (low < 0 || v[i] < v[low])) low = i;
  if (low < 0) return -1;
  what = METER_NAME[low];
  return METER_ROOM[low];
}

// A tap on the star bar (one target, grove-steady-care D6): to the room the pet needs most, as a shortcut
// (nothing while navigation rests, nothing when nothing is needed).
static void shortcutTo(int room, const char* kind, const char* what);
static void onStarTap() {
  const char* what;
  const int room = neededRoom(what);
  if (room < 0) { Serial.println("[rooms] shortcut star: nothing needed"); return; }
  shortcutTo(room, "star", what);
}

// --- rub to cuddle, tap to hop (play-and-games D1, groups 2.x) ---
// pethit forwards the pet-box touch edges; one TravelMeter classifies them. A re-press within
// BRIDGE_MS / BRIDGE_PX of a release continues the same session (resistive contact drops), so a
// session is only scored once the finger has stayed up past the bridge.
static bool petAsleep() { return pet.napping() || pet.nightSleeping() || s_dozing; }
// Cuddles, taps and the bath work only while the pet is at home and nothing modal covers it.
static bool canTouchPet() {
  return pet.presence() == Presence::Home && !s_eggOn && !s_pickerOpen && s_mode == Mode::Normal && pet_view::visible();
}

// --- the morning reveal (grove-and-rooms D13) ---
// A credited good-care day leaves the active animal's pendingReveal set. It plays at the child's touch: a
// finger on the lit screen, the tap that woke a dark screen included (it still presses nothing; touchRead
// keeps s_swallowTouch set until its release), with the pet hatched, awake, home, in Normal mode and not
// busy. The check is level-triggered (a finger down now), so a screen that lit by itself and was never
// touched shows nothing, however long it stays lit. Then: the banner names the newest unlock, a sparkle
// burst plays at it if the Grove is shown (else the next time it is shown: revealBurstTick), and the flag is
// cleared and saved at once, so a reboot never replays it.
static const TextId UNLOCK_TEXT[grove::UNLOCK_COUNT] = {TextId::GroveFlowers, TextId::GrovePond, TextId::GroveSwing,
                                                        TextId::GroveTreehouse};
static const char* const UNLOCK_NAME[grove::UNLOCK_COUNT] = {"flowers", "pond", "swing", "treehouse"};

// The sparkle at the unlock (the newest flower for flowers) and its reaction (sway, ripple, lit window, wiggle).
static void revealBurstNow(grove::Unlock u, uint32_t now) {
  const int nf = grove::flowers(grove_save::rec(activeSpeciesIndex()).goodDays);
  const Rect r = u == grove::UNLOCK_FLOWERS ? grove_view::flowerRect(nf - 1) : grove_view::rect(u);
  if (!r.w) { Serial.printf("[grove] reveal burst %s: not shown, dropped\n", UNLOCK_NAME[u]); return; }
  const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
  int spread = (r.w > r.h ? r.w : r.h) / 2;
  if (spread < 24) spread = 24;
  if (spread > 60) spread = 60;
  fx::burst(fx::Particle::Spark, cx, cy, 6, (uint8_t)spread);
  grove_view::react(u, now, nf - 1);
  Serial.printf("[grove] reveal burst %s at %d,%d (box %d,%d %dx%d)\n", UNLOCK_NAME[u], cx, cy, r.x, r.y, r.w, r.h);
}

static void revealTick(uint32_t now, bool home) {
  const int slot = activeSpeciesIndex();
  grove::GroveState& g = grove_save::rec(slot);
  if (!g.pendingReveal) return;
  bool touch = s_touchDown || s_swallowTouch;
#ifdef DEBUG_KEYS
  touch = touch || s_dbgTouchDown;
#endif
  // D6: a growing-up party and a milestone party play first, also one still pending (the waking tap cannot start a
  // party; the milestone waits a touch for the party's banners). The banner queue (3) must be empty: a dropped
  // reveal banner would be lost with the flag already cleared. All level-triggered: the next touch plays it.
  const life::LifeRec& lr = activeLife();
  if (!touch || s_dark || s_mode != Mode::Normal || !home || s_party.active || (life::named(lr) && life::partyPending(lr)) ||
      fx::bannerBusy() || s_eggOn || s_pickerOpen || milestoneDue() || ideaJoyBusy() ||
      namepad::isOpen() || lr.kind != (uint8_t)life::Kind::Hatched || petAsleep() || pet.stageNapping() ||
      eat.active || play_.active || cln.active || slp.active || !pet_view::visible())
    return;
  const grove::Unlock u = grove::newest(g.goodDays);
  char buf[48];
  snprintf(buf, sizeof(buf), "%s %s", tr(TextId::GroveGrew), tr(UNLOCK_TEXT[u]));
  fx::banner(buf);   // no banner burst: the pool's sparkles go to the unlock
  const bool groveNow = rooms::current() == rooms::GROVE;
  Serial.printf("[grove] reveal %s good=%u unlock=%s (%s): banner \"%s\", burst %s\n", activeSpecies().name,
                (unsigned)g.goodDays, UNLOCK_NAME[u], s_swallowTouch ? "waking tap" : "touch", buf,
                groveNow ? "now" : "when the Grove shows");
  g.pendingReveal = 0;
  grove_save::writeNow();
  grove_save::log(slot, groveToday(), "revealed");
  if (groveNow) { s_revealBurst = grove::UNLOCK_COUNT; revealBurstNow(u, now); }
  else s_revealBurst = u;
}

// A reveal that played in another room sparkles its unlock once the Grove is really shown: lit, in Normal
// mode (not a game on the Grove's sky), the scene not covered, the unlock drawn. Polled, so an automatic move
// that passes through the Grove (a dark wake, a game's start) does not use it up.
static void revealBurstTick(uint32_t now) {
  if (s_revealBurst >= grove::UNLOCK_COUNT) return;
  if (rooms::current() != rooms::GROVE || s_dark || s_mode != Mode::Normal || s_pickerOpen || s_eggOn ||
      namepad::isOpen() || !grove_view::shown(s_revealBurst))
    return;
  const grove::Unlock u = s_revealBurst;
  s_revealBurst = grove::UNLOCK_COUNT;
  Serial.printf("[grove] reveal burst %s: the Grove is shown\n", UNLOCK_NAME[u]);
  revealBurstNow(u, now);
}

static uint8_t s_freshTricks = 0;   // tricks the last addPlayPoint() just taught (cleared by announceTricks)

// Tricks (play-and-games 8.2): inGameMode() here is a game being exited (gameFinish); taps run in Normal only. Never sick, asleep, eating, hidden or in a game (the rig refuses a
// trick while a game steers the feet). `which` < 0 picks a random known trick; false = nothing ran.
static bool performTrick(uint32_t now, int which = -1) {
  if (petAsleep() || pet.sick() || eat.active || play_.active || !(s_mode == Mode::Normal || inGameMode()) || pet.presence() != Presence::Home) return false;
  play::Trick t;
  if (which >= 0) t = (play::Trick)which;
  else if (!play::pickTrick(play_save::rec(activeSpeciesIndex()).tricks, esp_random(), t)) return false;
  const bool ok = pet_view::trick(t, now);
  if (ok) Serial.printf("[play] trick %s\n", play::trickName(t));
  return ok;
}

// The "<name> learned ..." banner of each trick, indexed by play::Trick (its bit is 1 << index).
static const TextId TRICK_LEARNED[] = {TextId::TrickFlip, TextId::TrickDance, TextId::TrickWink, TextId::TrickBow,
                                       TextId::TrickPeekaboo, TextId::TrickWiggle, TextId::TrickJump};
static_assert(sizeof(TRICK_LEARNED) / sizeof(TRICK_LEARNED[0]) == play::TRICK_COUNT, "one banner per Trick");

// Banner + one performance for a freshly learned trick (the highest new bit wins when several are new).
static void announceTricks(uint32_t now) {
  const uint8_t f = s_freshTricks;
  s_freshTricks = 0;
  int t = play::TRICK_COUNT - 1;
  while (t >= 0 && !(f & play::trickBit((play::Trick)t))) t--;
  if (t < 0) return;
  char b[48];
  const life::LifeRec& lr = activeLife();
  snprintf(b, sizeof(b), tr(TRICK_LEARNED[t]), life::named(lr) ? lr.name : activeSpecies().displayName);
  fx::banner(b, fx::Burst::Stars);
  if (pet_view::onRig()) performTrick(now, t);
}

// One play point for the active animal; tricks learned at 3 / 7 points are recorded (and saved at once).
static play_save::Rec& addPlayPoint() {
  play_save::Rec& r = play_save::rec(activeSpeciesIndex());
  const int before = r.points;
  r.points = play::addPoint(r.points);
  const uint8_t fresh = play::newTricks(before, r.points);
  play_save::markDirty();
  if (fresh) { r.tricks |= fresh; s_freshTricks |= fresh; play_save::writeNow(); }
  return r;
}

// The BOOK tap (books D2/D3): eligibility is sampled BEFORE the read and the nap wake (a sleeping or
// already reading pet does not start a counted book). `debug` (key R) counts with the gap ignored.
static void startRead(bool debug) {
  if (!s_read.pending) {
    const bool ok = activeLife().kind == (uint8_t)life::Kind::Hatched && pet.presence() == Presence::Home &&
                    pet_view::visible() && !petAsleep() && pet.emotion() != Emotion::Reading;
    s_read.pending   = true;
    s_read.startedOk = ok || debug;
    s_read.ignoreGap = debug;
    s_read.slot      = (int8_t)activeSpeciesIndex();
  }
  pet.read();
  wakeFromStageNap("care");
  careNote(life::CareKind::Read);
}

// The end of a pending read (Pet's Reading is over): count it, stamp the slot's gap, spark at the
// head and announce a trick the book taught (performed only if a trick may start; it stays learned).
static void finishRead(uint32_t now) {
  const PendingRead rd = s_read;
  s_read = PendingRead();
  const int slot = activeSpeciesIndex();
  const bool stillOk = rd.slot == slot && pet.presence() == Presence::Home && !s_pickerOpen && pet_view::visible();
  const bool have = slot < BOOK_SLOTS && (s_haveBook & (1u << slot)) && !rd.ignoreGap;
  if (slot >= BOOK_SLOTS || !play::bookCounts(rd.startedOk, stillOk, now - s_lastBookMs[slot], have)) return;
  s_lastBookMs[slot] = now;
  s_haveBook |= (uint8_t)(1u << slot);
  play_save::Rec& r = play_save::rec(slot);
  const int before = r.books;
  if (r.books < 255) r.books++;
  const uint8_t fresh = play::newBookTricks(before, r.books) & (uint8_t)~r.tricks;
  play_save::markDirty();
  if (fresh) { r.tricks |= fresh; s_freshTricks |= fresh; play_save::writeNow(); }
  int hx, hy, hw;
  if (headForFx(hx, hy, hw)) fx::burst(fx::Particle::Spark, hx, hy, 6, 50);
  Serial.printf("[play] %s book n=%u tricks=%u\n", activeSpecies().name, (unsigned)r.books, (unsigned)r.tricks);
  todayNote(today::CareEvent::BookCounted);       // today's idea (D5): its reaction waits for the trick below
  if (s_freshTricks) announceTricks(now);
}

static void creditCuddleSession() {
  if (s_cdBeats >= play_tune::CUDDLE_SESSION_BEATS) {
    careStar(grove::CARE_PLAY, s_cdFun0);         // a cuddle session: Fun when it began (grove-steady-care D2)
    const play_save::Rec& r = addPlayPoint();
    announceTricks(millis());
    Serial.printf("[play] %s cuddle x%d -> pts=%u tricks=%u\n", activeSpecies().name, s_cdBeats, (unsigned)r.points, (unsigned)r.tricks);
    todayNote(today::CareEvent::Cuddle);          // a cuddle of >= 3 beats (D5)
  }
  s_cdSession = false;
  s_cdBeats = 0;
}

static void onPetEdge(pethit::Edge edge, int x, int y) {
  const uint32_t now = millis();
  if (!canTouchPet() || pet_view::visiting()) return;
  if (edge == pethit::PRESS) {
    if (s_cdSession && play::bridges(s_cdRelMs, s_cdRelX, s_cdRelY, now, x, y)) {
      s_cuddle.sample(x, y, now);               // the same touch after a contact drop
    } else {
      if (s_cdSession) creditCuddleSession();
      s_cuddle.begin(x, y, now);
      s_cdSession = true;
      s_cdBeats = 0;
      s_cdFun0 = pet.fun();                     // before this session's first beat adds Fun
    }
    s_cdDown = true;
  } else if (edge == pethit::PRESSING) {
    if (!s_cdDown) return;
    if (s_cuddle.sample(x, y, now)) {           // a beat (paced, jitter-filtered)
      if (petAsleep()) {
        fx::burst(fx::Particle::Heart, x, y - 8, 1, 8);   // a sleeping pet gets a heart only: no needs, no waking
      } else {
        pet.addFun(play_tune::CUDDLE_FUN);
        if (s_cdBeats == 0) fx::say(&icon_need_fun_16, tr(TextId::PlayHihi));
        s_cdBeats++;
        fx::burst(fx::Particle::Heart, x, y - 8, 1, 8);
        s_happyUntil = now + 1500;
      }
    }
  } else {   // RELEASE
    if (!s_cdDown) return;
    s_cdDown = false;
    s_cdRelMs = now; s_cdRelX = x; s_cdRelY = y;
    if (s_cuddle.end(now)) {
      s_cdSession = false;
      if (!petAsleep() && !pet.sick() && !eat.active && !play_.active && !pet_view::tricking()) {
        if (!performTrick(now)) pet_view::hop(now);   // a tap: a random learned trick, else a small hop
      }
    }
  }
}

// Babies' naps and a grown-up's favourite flourish (hatch-and-grow D13, D10). Once per frame.
static void lifeBehaviourTick(uint32_t now, bool home) {
  static uint32_t last = 0;
  const uint32_t dt = (last && !s_dark) ? now - last : 0;   // a dark gap's awake time is accrued by chargeCare (power-saving D7)
  last = now;
  const life::LifeRec& r = activeLife();
  const bool hatched = r.kind == (uint8_t)life::Kind::Hatched;
  const bool idleScene = s_mode == Mode::Normal && !eat.active && !play_.active && !cln.active && !slp.active &&
                         !s_bubble.active && !s_party.active && !s_pickerOpen && !namepad::isOpen() && !s_eggOn;

  // ---- naps: awake time counts while the pet is up, at home, in the daytime, with a known clock ----
  if (s_napEndMs && !pet.stageNapping()) { s_napEndMs = 0; s_napAwakeMs = 0; }   // a care action ended it (Pet::careHook)
  if (pet.emotion() == Emotion::Excited || s_touchDown || pet.night()) s_napAwakeMs = 0;
  const life::NapPolicy np = hatched ? life::napPolicy((life::Stage)r.stage) : life::NapPolicy{0, 0};
  if (pet.stageNapping()) {
    if (!home || pet.night() || pet.schoolWindow() || (int32_t)(now - s_napEndMs) >= 0) wakeFromStageNap("done");
  } else if (np.awakeMin && home && idleScene && !pet.night() && !pet.schoolWindow() && !pet.napping() &&
             !pet.nightSleeping() && !pet.sick() && s_timeSynced) {
    s_napAwakeMs += dt;
    if (s_napAwakeMs >= np.awakeMin * 60000u / NAP_SCALE_DIV) {
      pet.setStageNap(true);
      s_napEndMs = now + np.napMin * 60000u / NAP_SCALE_DIV;
      if (s_napEndMs == 0) s_napEndMs = 1;
      Serial.printf("[life] nap start (%u min)\n", (unsigned)np.napMin);
    }
  } else if (!np.awakeMin) {
    s_napAwakeMs = 0;
  }

  // ---- favourite flourish: a grown-up about every 4 minutes, a teen's hint about every 8 (style-reveal);
  //      home, Happy, awake. A teen's style is its current leader, so the hint follows the care ----
  life::Style style = life::flourishStyle(r);
#ifdef DEBUG_KEYS
  if (s_dbgStyle >= 0) style = (life::Style)(s_dbgStyle + 1);
#endif
  if (style == life::Style::None || !home || !idleScene || pet.emotion() != Emotion::Happy || pet.stageNapping() ||
      pet.nightSleeping() || fx::speaking() || !pet_view::visible()) {
    return;
  }
  if (s_nextFlourish == 0) { s_nextFlourish = now + flourishEveryMs(r); return; }
  if ((int32_t)(now - s_nextFlourish) < 0) return;
  s_nextFlourish = now + flourishEveryMs(r);
  int hx = 160, hy = 90, hw = 0;
  headForFx(hx, hy, hw);
  switch (style) {
    case life::Style::Sparkly:    fx::burst(fx::Particle::Spark, hx, hy + 8, 6, 44); break;
    case life::Style::Sporty:     pet_view::hop(now); break;
    case life::Style::Sleepyhead: fx::say(&icon_moon); break;      // a yawn: a drowsy bubble (no new body art)
    case life::Style::Foodie:     fx::say(&icon_treat); break;     // thinking of a snack
    default: break;
  }
  Serial.printf("[life] flourish style %u (stage %u)\n", (unsigned)style, (unsigned)r.stage);
}

// --- the morning dream (fresh-days-and-wardrobe D6; daily-surprises "The morning dream") ---
// Once a day, after the day's first touch with the pet awake and home, the thought bubble tells yesterday's highlight
// (today::dreamFor: the idea done, else the visitor met, else a daydream) for 5 s with the dream mark, ahead of a
// wish, the idea, a daydream and the plug, in any mood. The morning order is the touch chain (D6): a growing-up
// party, a milestone party (a touch later), the grove reveal and the birthday greeting play first; the dream
// waits while any of them is pending or its banners show, so it follows them without another touch (the latch).
// FLAG_TOLD is saved when the 5 s end (a pause first, e.g. a meal right away: it comes back at the next turn).
static const uint32_t MORNING_DREAM_MS    = 5000;   // the dream shows this long
static const uint32_t MORNING_DREAM_AFTER = 1000;   // ... and starts this long after the bubble before it hid
static const uint32_t MORNING_DREAM_GRACE_MS = 3000;   // after a touch, the dream holds the wishes this long (bubbleTick)
static uint32_t s_dreamTouchAt   = 0;               // the last pass with a finger down, the pet awake and home
static int8_t   s_dreamTouchSlot = -1;              // the latch: the animal and grove day of the last touch with the
static uint16_t s_dreamTouchDay  = 0;               // pet awake and home (RAM: after a restart, a touch again)
static uint16_t s_dreamDay       = 0;               // the day the showing dream belongs to (FLAG_TOLD goes there)

// Every pass, from bubbleTick: a touch (as the reveal's: the waking tap too) with the pet awake and home arms the day's dream.
// A day change the 1 s look has not seen yet is looked at now (as todayNote), so the tap's own pass sees the dream owed.
static void dreamTouchTick(uint32_t now) {
  bool touch = s_touchDown || s_swallowTouch;
#ifdef DEBUG_KEYS
  touch = touch || s_dbgTouchDown;
#endif
  if (!touch || pet.presence() != Presence::Home || s_eggOn || petAsleep() || pet.stageNapping()) return;
  s_dreamTouchAt = now;
  const int slot = activeSpeciesIndex();
  const uint16_t day = groveToday();   // (the waking tap can come before todayLook's roll-over: the day, not r.day)
  if (slot == s_dreamTouchSlot && day == s_dreamTouchDay) return;
  s_dreamTouchSlot = (int8_t)slot;
  s_dreamTouchDay = day;
  if (slot < 0 || slot >= CARE_SLOTS) return;
  const today::TodayRec& r = today_save::rec(slot);
  if (!r.scene || day > r.day) todayLook(now, true);
  if (!(r.flags & today::FLAG_TOLD) || r.day != day) Serial.printf("[today] first touch of day %u: the dream may come\n", (unsigned)day);
}

// The dream is armed (D6): the active hatched, named animal, not on its hatch day (life day 1), the open day owes its
// dream (today::dreamOwed) and the day's touch came. From then on it is the next free bubble turn; while it holds
// the other bubbles back, see bubbleTick.
static bool morningDreamArmed() {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS || slot != s_dreamTouchSlot) return false;
  const uint16_t day = groveToday();
  if (day != s_dreamTouchDay || !today::dreamOwed(today_save::rec(slot), day)) return false;
  const life::LifeRec& lr = activeLife();
  if (lr.kind != (uint8_t)life::Kind::Hatched || !life::named(lr)) return false;
  return life::currentDay(lr, lifeUtc(), lifeTz()) > 1;   // the hatch day: no dream
}

// ... and nothing ahead of it in the morning order is pending or playing (D6).
static bool morningDreamClear() {
  const life::LifeRec& lr = activeLife();
  return !life::partyPending(lr) && !s_party.active && !milestoneDue() && !grove_save::rec(activeSpeciesIndex()).pendingReveal &&
         !decor::greetingPending() && !fx::bannerBusy() && !ideaJoyBusy();
}

// The dream's picture: an idea's picture, a visitor's icon (26-32 px, centred like any picture), else (also a
// missing picture) the species' next daydream (advances b.dream). False: nothing to show.
static bool morningDreamPick(BubbleAnim& b, const today::Dream& d) {
  b.morningWhat = d.what;
  if (d.kind == today::DreamKind::Idea && anim::ideaPicture((today::Idea)d.what)) { b.morning = 1 + (uint8_t)d.kind; return true; }
  if (d.kind == today::DreamKind::Visitor && visitor_view::icon((today::Scene)d.what, 0)) { b.morning = 1 + (uint8_t)d.kind; return true; }
  const Species& sp = activeSpecies();
  if (sp.dreamN <= 0) return false;
  b.dream = (b.dream + 1) % sp.dreamN;
  b.morning = 1 + (uint8_t)today::DreamKind::Daydream;
  b.morningWhat = 0;
  return true;
}

static const void* morningDreamPicture(const BubbleAnim& b) {
  switch ((today::DreamKind)(b.morning - 1)) {
    case today::DreamKind::Idea:    return anim::ideaPicture((today::Idea)b.morningWhat);
    case today::DreamKind::Visitor: return visitor_view::icon((today::Scene)b.morningWhat, 0);
    default: { const Species& sp = activeSpecies(); return b.dream < sp.dreamN ? sp.dreams[b.dream] : nullptr; }
  }
}

static const char* morningDreamName(const BubbleAnim& b) {
  switch ((today::DreamKind)(b.morning - 1)) {
    case today::DreamKind::Idea:    return today::ideaName(b.morningWhat);
    case today::DreamKind::Visitor: return today::sceneName(b.morningWhat);
    default:                        return "daydream";
  }
}

// The day's dream was told (its 5 s ran out), or there is nothing to tell: FLAG_TOLD saved, once a day.
static void morningDreamTold(uint16_t day, const char* why) {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS) return;
  today::TodayRec& r = today_save::rec(slot);
  if (r.day != day || (r.flags & today::FLAG_TOLD)) return;   // a new day meanwhile: that one owes its own
  r.flags |= today::FLAG_TOLD;
  today_save::commit();
  today_save::log(slot, why);
}

// What the home town's weather puts in the bubble now (real-weather D11). The snow cloud comes once an evening, which is
// kept in RAM: after a restart it may show once more.
static uint16_t s_snowToldDay = 0;
static forecast::Thought weatherThought(bool hatTurn) {
  const forecast::Forecast* f = forecastNow();
  if (!f) return forecast::Thought::None;
  const time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  const uint32_t owned = life::ownedMask(activeLife().gifts, activeWardrobe());
  const life::Piece worn = activeWornPiece();
  const auto free = [owned, worn](life::Piece p) { return (owned >> (int)p & 1) && worn != p; };
  forecast::ThoughtIn in;
  in.hasMax = weather::dayMax(now, tzOffsetMinutes(), groveToday(), in.maxC);
  in.beanie = free(life::Piece::Beanie);
  in.sunHat = free(life::Piece::SunHat);
  in.snowTomorrow = forecast::snowTomorrow(*f, now, tzOffsetMinutes(), s_schedule.wakeMin, s_schedule.bedtimeMin);
  in.snowTold = s_snowToldDay == groveToday();
  in.hatTurn = hatTurn;
  in.nowMin = lt.tm_hour * 60 + lt.tm_min;
  in.bedMin = s_schedule.bedtimeMin;
  return forecast::thought(in);
}
static life::Piece thoughtPiece(uint8_t t) {
  return t == (uint8_t)forecast::Thought::Beanie ? life::Piece::Beanie : t == (uint8_t)forecast::Thought::SunHat ? life::Piece::SunHat : life::Piece::None;
}

static const char* const WISH_NAME[] = {"none", "food", "drink", "play", "clean", "medicine"};   // indexed by Wish

// Once per frame (D8): once a day the morning dream before all else (fresh-days-and-wardrobe D6, above: 5 s, any
// mood, only a pause hides it), then a wish (3.8 s on, the next wish 12 s after it hides), else while Happy today's
// idea until it is done (fresh-days-and-wardrobe D5: it takes the daydream's turn, with the idea mark; a weather
// thought comes ahead of it, at most every second turn: weatherThought()), else
// the next daydream (the next one 20 s after). Only on the plain home screen with a hatched, awake pet and
// nothing else going on; a pause, a changed or granted wish, or a mood change hides it at once.
// While the cell is Low / VeryLow (battery-awareness D3) the plug is a third kind under the same gate: with
// no wish it takes the daydream's turn, in any mood; with a wish, every third bubble is the plug (wish, wish,
// plug), so a wish still shows at least every 32 s. It is never tappable and only a pause or a recovered
// battery hides it early.
// Returns the picture to show (nullptr = none).
static const void* bubbleTick(uint32_t now) {
  BubbleAnim& b = s_bubble;
  const Emotion e = shownEmotion();
  const battery::Level bl = s_batt.level();
  const bool lowBatt = bl == battery::Level::Low || bl == battery::Level::VeryLow;
  if (!lowBatt) b.wishRun = 0;   // the every-third count only runs while the plug is asked for
  const bool allowed = activeLife().kind == (uint8_t)life::Kind::Hatched && petShownNow() &&
                       !slp.active && !pet.napping() && !pet.stageNapping() && !pet.nightSleeping() &&
                       !eat.active && !play_.active && !cln.active && s_mode == Mode::Normal && !s_party.active &&
                       !s_pickerOpen && !namepad::isOpen() && !pet_view::tricking() && e != Emotion::Reading;
  const Wish w = pet.wish();
  dreamTouchTick(now);
  if (b.active) {
    const char* why = !allowed ? "paused"
                    : b.morning ? nullptr                        // the morning dream: any mood, beside a wish, its full 5 s
                    : b.plug ? (lowBatt ? nullptr : "battery")   // no wish / mood rule: it shows in any mood, beside a wish
                    : w != b.what ? "wish changed"
                    : (b.what == Wish::None && e != Emotion::Happy) ? "mood"
                    : (b.idea && ideaDue() != (today::Idea)b.idea) ? "idea done" : nullptr;
    if (why || now - b.start >= (b.morning ? MORNING_DREAM_MS : BUBBLE_ON_MS)) {
      if (why) Serial.printf("[bubble] hide (%s)\n", why);
      else if (b.morning) {
        Serial.printf("[bubble] morning dream %s told\n", morningDreamName(b));
        morningDreamTold(s_dreamDay, "dream told");
      }
      b.active = false;
      b.morning = 0;
      b.next = now + WISH_GAP_MS;
    }
  }
  const Species& sp = activeSpecies();
  // The morning dream (D6) takes the next turn ahead of everything else, a moment after the bubble before it hid
  // (not the wish gap: it answers the morning's touch), in any mood, once nothing ahead of it is left; not on a dark
  // screen or over a speech bubble (it would run unseen).
  // While it is armed it holds every other bubble back only while it is about to show: it is clear (nothing ahead of
  // it), or something ahead of it is playing and ends by itself (banners, the idea's reaction; a party already
  // pauses all bubbles), or a touch was just made (MORNING_DREAM_GRACE_MS: its party or reveal starts on that touch,
  // later in the loop than this tick).
  // Ahead of it and waiting for another touch (a party pending after the waking tap, the milestone's touch, a
  // reveal the touch could not start), it holds nothing: the wishes take their usual turns (a wish at least every
  // 16 s) and the dream takes the next free turn once it is clear.
  const bool dreamArmed = !b.active && allowed && morningDreamArmed();
  const bool dreamClear = dreamArmed && morningDreamClear();
  const bool joyPlays = ideaJoyBusy() && (s_ideaJoy.happy || !s_dimmed);   // a care present waits for an undimmed screen
  const bool dreamHolds = dreamArmed && (dreamClear || fx::bannerBusy() || joyPlays || now - s_dreamTouchAt < MORNING_DREAM_GRACE_MS);
  if (dreamClear && !s_dark && !fx::speaking() && (int32_t)(now - b.next) >= -(int32_t)(WISH_GAP_MS - MORNING_DREAM_AFTER)) {
    const today::TodayRec& r = today_save::rec(activeSpeciesIndex());
    const today::Dream d = today::dreamFor(r.prevHighlight, r.prevDay, r.day);
    s_dreamDay = r.day;
    if (morningDreamPick(b, d)) {
      b.active = true; b.start = now; b.what = Wish::None; b.plug = false; b.idea = 0;
      b.next = now + MORNING_DREAM_MS + WISH_GAP_MS;
      Serial.printf("[bubble] morning dream %s (%s; prev 0x%02X@%u, day %u)\n", morningDreamName(b),
                    d.kind == today::DreamKind::Idea ? "the idea done" : d.kind == today::DreamKind::Visitor ? "the visitor met" : "a daydream",
                    (unsigned)r.prevHighlight, (unsigned)r.prevDay, (unsigned)r.day);
    } else {
      b.morning = 0;
      Serial.println("[bubble] morning dream: no picture, none told");
      morningDreamTold(s_dreamDay, "dream (no picture)");
    }
  }
  if (!b.active) b.weather = 0;
  if (!b.active && allowed && !dreamHolds && (int32_t)(now - b.next) >= 0) {
    const bool dreamTurn = (int32_t)(now - b.next) >= (int32_t)(DREAM_GAP_MS - WISH_GAP_MS);
    const forecast::Thought wt = !lowBatt && w == Wish::None && e == Emotion::Happy && dreamTurn ? weatherThought(b.hatTurn) : forecast::Thought::None;
    if (lowBatt && (w != Wish::None ? b.wishRun >= 2 : dreamTurn)) {
      b.active = true; b.start = now; b.what = Wish::None; b.plug = true; b.wishRun = 0; b.idea = 0; b.morning = 0;
      b.next = now + BUBBLE_ON_MS + WISH_GAP_MS;
      Serial.println("[bubble] plug");
    } else if (w != Wish::None) {
      if (anim::wishPicture(w)) {
        b.active = true; b.start = now; b.what = w; b.plug = false; b.idea = 0; b.morning = 0; b.next = now + BUBBLE_ON_MS + WISH_GAP_MS;   // (a hide moves it)
        if (lowBatt) b.wishRun++;
        Serial.printf("[bubble] wish %s\n", WISH_NAME[(int)w]);
      }
    } else if (wt != forecast::Thought::None) {      // the weather (real-weather D11), the hats every second turn at most
      b.weather = (uint8_t)wt;
      if (wt == forecast::Thought::Snow) s_snowToldDay = groveToday(); else b.hatTurn = false;
      b.active = true; b.start = now; b.what = Wish::None; b.plug = false; b.idea = 0; b.morning = 0; b.next = now + BUBBLE_ON_MS + WISH_GAP_MS;
      Serial.printf("[bubble] weather %s\n", wt == forecast::Thought::Snow ? "snow cloud" : wt == forecast::Thought::Beanie ? "beanie" : "sun hat");
    } else if (e == Emotion::Happy && dreamTurn && ideaDue() != today::Idea::None) {   // today's idea first (D5)
      b.hatTurn = true;
      b.idea = (uint8_t)ideaDue();
      b.active = true; b.start = now; b.what = Wish::None; b.plug = false; b.morning = 0; b.next = now + BUBBLE_ON_MS + WISH_GAP_MS;
      Serial.printf("[bubble] idea %s\n", today::ideaName(b.idea));
    } else if (e == Emotion::Happy && sp.dreamN > 0 && dreamTurn) {
      b.hatTurn = true;
      b.dream = (b.dream + 1) % sp.dreamN;
      b.active = true; b.start = now; b.what = Wish::None; b.plug = false; b.idea = 0; b.morning = 0; b.next = now + BUBBLE_ON_MS + WISH_GAP_MS;
      Serial.printf("[bubble] dream %d\n", b.dream);
    }
  }
  if (!b.active) return nullptr;
  if (b.morning) return morningDreamPicture(b);
  if (b.plug) return &icon_wish_plug;
  if (b.what != Wish::None) return anim::wishPicture(b.what);
  if (b.weather) return b.weather == (uint8_t)forecast::Thought::Snow ? &icon_snow_cloud : nullptr;   // a hat is drawn, not a picture
  if (b.idea) return anim::ideaPicture((today::Idea)b.idea);
  return b.dream < sp.dreamN ? sp.dreams[b.dream] : nullptr;
}

// Once per frame: score a finished session after the bridge time; recover from a lost RELEASE.
static void cuddleTick(uint32_t now) {
  if (s_cdDown && !s_touchDown) onPetEdge(pethit::RELEASE, s_cdRelX, s_cdRelY);   // pethit hid mid-touch: no release edge came
  if (s_cdSession && !s_cdDown && now - s_cdRelMs > play_tune::BRIDGE_MS) creditCuddleSession();
  if (s_happyUntil && (int32_t)(now - s_happyUntil) >= 0) s_happyUntil = 0;
  pethit::enable(canTouchPet() && !pet_view::visiting());   // a visit takes the pet away: no cuddle on its empty spot
}

// --- grove play (grove-and-rooms D11, story 8): the ball in the grass, visits, show-off tricks ---
// A tap on the resting ball kicks it (PLAY_KICK) as a play. A tap on the pond, swing or treehouse sends an awake,
// well, idle pet at home on a ~3 s visit (play::visitPose through pet_view: the trick overlay, so kick > visit >
// tic > emotion); otherwise the unlock only reacts. Both count as a quick play: Fun, weight burn and a play star (when Fun was low),
// no play point. A flower only wiggles.
struct GroveVisit {
  bool on = false;
  bool puddle = false;        // the wet day's puddle / snow pile (fresh-days-and-wardrobe D7): the pond's splash visit there
  bool visitor = false;       // the day's visitor (visitors-stay-and-play D2): the moment together, `kind`'s table
  grove::Unlock u = grove::UNLOCK_POND;
  today::Scene kind = today::Scene::None;   // the visitor's kind (visitor only)
  int reach = 0;
  uint32_t start = 0;         // the tap's `now`: pet_view::visit's start, and the visitor's moment's (3.2) — one clock
  int homeX = 0, homeY = 0;   // the head anchor at the start (the end is logged against it)
  bool checkHome = false;     // cut short: log the head anchor on the next pass, once the rig placed it home
};
static GroveVisit s_gv;

static play::Visit visitKind(grove::Unlock u) {
  return u == grove::UNLOCK_SWING ? play::Visit::Swing : u == grove::UNLOCK_POND ? play::Visit::Pond : play::Visit::Treehouse;
}
// The day's visitor's table (D2): play::Visit Butterfly..Frog follow today::Scene's visitors 1..6.
static_assert((int)play::Visit::Frog - (int)play::Visit::Butterfly == (int)today::Scene::Frog - (int)today::Scene::Butterfly,
              "play::Visit's visitors follow today::Scene's");
static play::Visit visitorVisit(today::Scene k) {
  return (play::Visit)((int)play::Visit::Butterfly + (int)k - (int)today::Scene::Butterfly);
}

// Why the pet can't play in the Grove right now (nullptr = it can): at home and hatched, Normal mode, nothing
// modal, awake, and nothing else running. `visit` also needs it well (a sick pet may kick, as it may quick-play).
static const char* grovePlayRefusal(bool visit) {
  if (pet.presence() != Presence::Home || s_eggOn || !pet_view::visible()) return "not home";
  if (activeLife().kind != (uint8_t)life::Kind::Hatched) return "not hatched";
  if (s_mode != Mode::Normal || s_pickerOpen || namepad::isOpen() || s_party.active) return "busy";
  if (petAsleep() || pet.stageNapping()) return "asleep";
  if (visit && pet.sick()) return "sick";
  if (eat.active) return "eating";
  if (play_.active || cln.active || pet_view::tricking() || pet.emotion() == Emotion::Reading || s_cdDown) return "busy";
  if (rooms::current() != rooms::GROVE) return "not in the Grove";
  return nullptr;
}

// The ball in the grass: the kick, as a play (quick play's accounting: a play star when Fun was low, Fun + weight burn, the stars
// burst, a care note; no play point). Asleep: the sleepy bubble, as the Games corner's buttons. A visit gives way.
static void onBallTap(uint32_t now) {
  if (pet_view::visiting()) { pet_view::cancelVisit(); Serial.println("[grove] visit cut short (the ball: kick > visit)"); }
  const char* why = grovePlayRefusal(false);
  if (why && !strcmp(why, "asleep") && pet.presence() == Presence::Home) fx::say(&icon_moon, tr(TextId::PlaySleeping));
  if (why || !playKindSupported(PLAY_KICK)) {
    Serial.printf("[play] grove ball: %s, no kick\n", why ? why : "no kick for this animal");
    return;
  }
  const unsigned fun0 = pet.fun();
  careStar(grove::CARE_PLAY, (uint8_t)fun0);      // the pop first, the play's stars after (as quick play)
  pet.play(); startPlay(now, PLAY_KICK); rewardFor(Reward::Play);
  careNote(life::CareKind::Play);
  Serial.printf("[play] grove ball: kick (Fun %u -> %u, weight %u)\n", fun0, (unsigned)pet.fun(), (unsigned)pet.state().weight);
}

// The visit's log name: the unlock's visit, the puddle / snow pile's, or the visitor's kind.
static const char* visitLogName() {
  if (s_gv.puddle) return grove_view::wet() == grove_view::Wet::Pile ? "snow pile" : "puddle";
  if (s_gv.visitor) return play::visitName(visitorVisit(s_gv.kind));
  return play::visitName(visitKind(s_gv.u));
}

static void visitLog(const char* what) {
  int hx = 0, hy = 0, hw = 0;
  petHeadAnchor(hx, hy, hw);
  Serial.printf("[grove] visit %s %s: head at %d,%d (start %d,%d)\n", visitLogName(), what, hx, hy, s_gv.homeX, s_gv.homeY);
}

// A visit is over or was cut short: the pet is on its spot again; the emotion floor and the idle rotation resume.
// Every end goes through here (done, visitTick's cut-short, and the kick / play cancels, a pass later).
// (s_gv.puddle / s_gv.visitor stay set: the "back on its spot" line still names the visit.)
static void visitEnded(uint32_t now, const char* why) {
  if (s_gv.visitor) {                              // the visitor's half ends first (D4): it rejoins its wander, then the twin hides
    const bool was = visitor_view::endMoment();    // (false: it is on its way back already, from 2250, or the Grove was left)
    Serial.printf("[today] visitor %s moment over (%s): %s\n", today::sceneName((uint8_t)s_gv.kind), why,
                  was ? "rejoins its wander" : rooms::current() != rooms::GROVE ? "the twin went with the Grove" : "already on its way back");
  }
  s_gv.on = false;
  updateGiraffe(shownEmotion());
  engine.enterIdle(now);
  visitLog(why);
}

// --- the day's visitor (fresh-days-and-wardrobe D7, visitors-stay-and-play D1, D5; daily-surprises "The visitor") ---
// main owns the gate and the meeting; ui/visitor the image and its paths (core/critter). On a visitor day the critter
// is in the Grove whenever the pet is home and awake outside the night window (pet.night(): bedtime to wake time,
// as the care rules; so a snail day still has its snail at 17:00 in December, after sunset), for the whole day,
// however often it is tapped; ui/visitor moves it only with the Grove shown. A tap (grove_view's TAP_VISITOR,
// hit-tested before the unlocks) saves FLAG_MET on the day's first (D1: "met" = tapped once today, whatever the pet is
// doing); then a free pet plays a moment with it (D2: the kind's grove visit, a quick play), else only its move plays
// and the pet looks at it with a few hearts (the eyes through pet_view, the one pet writer). When the night window
// starts, or the day ends, while it is shown in the Grove, it does its move as a goodbye and leaves by the nearest
// edge (D5), and does not come back that day. Meeting it changes no need, star or level (a moment is a quick play).
struct Meeting {              // the pet's eyes on the visitor after a tap
  bool pending = false;
  int8_t slot = -1;           // the animal it belongs to (a swap drops it)
  uint32_t at = 0;            // the last tap
};
static Meeting s_meet;
static const uint32_t VISITOR_GAZE_MS = 2500;   // the pet keeps its eyes on it through the move and a little after

// RAM only (no save data): the visitor the last pass showed (for the goodbye: it tells the night, or a day that
// ended, from any other reason it stops being due), and the goodbye said today, keyed by the animal, the day's scene
// and the day, so it clears itself when any of them changes (a swap, a new day, the '{' debug key).
struct VisitorSeen {
  today::Scene kind = today::Scene::None;
  int8_t slot = -1;
  uint16_t day = 0;           // the animal's day record it was shown on
  uint32_t at = 0;
};
static VisitorSeen s_visSeen;
static const uint32_t VISITOR_SEEN_MS = 1000;   // a pass that came later (a picker, the keypad or an egg in between) saw nothing shown
struct VisitorBye {
  int8_t slot = -1;
  uint8_t kind = 0;           // today::Scene
  uint16_t day = 0;
};
static VisitorBye s_visBye;

// Today's visitor while it may still come (as ideaDue): the active hatched, named animal's fixed, open day is a
// visitor day, it has not said goodbye today, and the visitor has a picture. None otherwise.
static today::Scene visitorDue() {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS) return today::Scene::None;
  const life::LifeRec& lr = activeLife();
  if (lr.kind != (uint8_t)life::Kind::Hatched || !life::named(lr)) return today::Scene::None;
  const today::TodayRec& r = today_save::rec(slot);
  if (!r.scene || groveToday() > r.day) return today::Scene::None;
  if (s_visBye.slot == slot && s_visBye.kind == r.scene && s_visBye.day == r.day) return today::Scene::None;   // said goodbye
  const today::Scene k = (today::Scene)r.scene;
  return today::isVisitor(k) && visitor_view::hasIcon(k) ? k : today::Scene::None;
}

// The visitor is on the screen now: shown in the Grove, which is the room in view, with the scenery on.
static bool visitorOnScreen() {
  int x, y;
  return rooms::current() == rooms::GROVE && visitor_view::centre(x, y);
}

// A tap on the visitor (D1, D2). First, whatever the pet is doing: the day's first tap saves FLAG_MET. Then, as
// onPuddleTap: an awake, well, idle pet at home goes to it on the kind's grove visit (play::visitPose), counted as a
// quick play exactly like an unlock visit (no idea: the visitor has no CareEvent); its hearts burst at the arrive cue
// (visitArrived). Otherwise (grovePlayRefusal, or any visit already on) only its move plays, and the pet looks at it
// with a few hearts. A tap during its own moment does nothing (the moment owns the visitor).
static void onVisitorTap(uint32_t now) {
  const int slot = activeSpeciesIndex();
  const today::Scene k = visitorDue();
  int vx = 0, vy = 0;
  if (k == today::Scene::None || visitor_view::leaving() || !visitor_view::centre(vx, vy)) {   // (tap()'s own test, without the move)
    Serial.printf("[today] visitor tap: %s\n", visitor_view::leaving() ? "it is saying goodbye" : "no visitor to meet now");
    return;
  }
  const char* name = today::sceneName((uint8_t)k);
  today::TodayRec& r = today_save::rec(slot);
  if (!(r.flags & today::FLAG_MET)) {          // the first tap of the day: met (D1); later taps write nothing
    r.flags |= today::FLAG_MET;
    today_save::commit();
    Serial.printf("[today] visitor %s met (first today)\n", name);
    today_save::log(slot, "visitor met");
  }
  if (s_gv.on && s_gv.visitor) {               // its moment is on: a second move would fight it (3.2's meet)
    Serial.printf("[grove] tap %s: playing with it already\n", name);
    return;
  }
  const char* why = pet_view::visiting() ? "on a visit" : grovePlayRefusal(true);
  if (!why) {
    const Rect pb = stagePetBox();
    const int reach = play::visitReach(pb.x, pb.w, vx, SCR_W, play_tune::VISIT_REACH_MAX);
    const unsigned fun0 = pet.fun();
    careStar(grove::CARE_PLAY, (uint8_t)fun0);    // a quick play, as an unlock visit (D2, grove-and-rooms D11)
    pet.play();
    careNote(life::CareKind::Play);
    updateGiraffe(shownEmotion());
    if (pet_view::visit(visitorVisit(k), reach, now)) {
      s_gv.on = true; s_gv.puddle = false; s_gv.visitor = true; s_gv.kind = k; s_gv.reach = reach; s_gv.start = now;
      int hw = 0;
      if (!petHeadAnchor(s_gv.homeX, s_gv.homeY, hw)) s_gv.homeX = s_gv.homeY = 0;
      s_meet = Meeting();                       // visitTick owns the eyes now
      // The visitor's half (D3, D4): where the pet will be once it has reached (its box, head and body, still at home
      // now, plus the reach); critter::meet works out each kind's spot from these (no species numbers).
      critter::Anchor a{};
      a.petX0 = (int16_t)(pb.x + reach);
      a.petX1 = (int16_t)(pb.x + pb.w - 1 + reach);
      a.petY0 = pb.y;
      int hx = 0, hy = 0;
      if (petHeadAnchor(hx, hy, hw)) {
        a.headX = (int16_t)(hx + reach); a.headY = (int16_t)hy; a.headHalfW = (int16_t)hw; a.head = true;
      }
      int bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
      if (petBodyBox(bx0, by0, bx1, by1)) {
        a.bodyX0 = (int16_t)(bx0 + reach); a.bodyY0 = (int16_t)by0; a.bodyX1 = (int16_t)(bx1 + reach); a.bodyY1 = (int16_t)by1;
        a.body = true;
      }
      if (!visitor_view::startMoment(k, a, s_gv.start))   // the same clock as the pet's visit
        Serial.printf("[today] visitor %s: no moment for it (the pet plays alone)\n", name);
      Serial.printf("[grove] visit %s start: reach %+d (pet box x %d-%d), Fun %u -> %u\n", name, reach, pb.x, pb.x + pb.w - 1, fun0,
                    (unsigned)pet.fun());
      return;
    }
    why = "the rig refused";
  }
  visitor_view::tap(now);                        // the pet can't come: only its move, the pet's eyes on it, hearts
  Serial.printf("[grove] tap %s: %s, the %s only does its move\n", name, why, name);
  s_meet = Meeting();
  s_meet.pending = true;
  s_meet.slot = (int8_t)slot;
  s_meet.at = now ? now : 1;
  int hx = 160, hy = 90, hw = 0;
  headForFx(hx, hy, hw);
  fx::burst(fx::Particle::Heart, hx, hy, 4, 36);
  if (visitor_view::centre(vx, vy)) pet_view::lookAt(vx, vy, pet_view::LOOK_PROP);
  Serial.printf("[today] %s meets the %s at %d,%d: its move, hearts\n", activeSpecies().name, name, vx, vy);
}

// The goodbye (D5): the visitor on screen does its move and leaves by the nearest edge, and is not shown again
// that day. False (nothing happens, nothing latched) when it is not on screen now.
static bool visitorBye(uint32_t now, int slot, today::Scene k, uint16_t day, const char* why) {
  if (!visitorOnScreen() || !visitor_view::bye(now)) return false;
  s_visBye.slot = (int8_t)slot;
  s_visBye.kind = (uint8_t)k;
  s_visBye.day = day;
  Serial.printf("[today] visitor %s says goodbye (%s)\n", today::sceneName((uint8_t)k), why);
  return true;
}

// Once a pass: the gate (home, awake, not the night window, visible, no egg or picker; ui/visitor adds the Grove
// shown and the scenery on), the goodbye when the night window starts or the day ends while the visitor was shown
// (every other reason it stops being due just hides it, as ever), and the pet's eyes on the visitor after a tap.
static void visitorTick(uint32_t now, bool home) {
  const int slot = activeSpeciesIndex();
  if (s_meet.pending && s_meet.slot != slot) {   // swapped away: its gaze is dropped
    Serial.println("[today] visitor gaze dropped (another animal)");
    s_meet = Meeting();
    visitor_view::want(today::Scene::None);       // reset: the new animal's visitor (maybe the same kind) starts afresh
  }
  const today::Scene due = visitorDue();
  const bool onShow = home && !s_eggOn && !s_pickerOpen && pet_view::visible();   // the pet is at home in the scene
  const bool show = due != today::Scene::None && onShow && !pet.night() && !petAsleep() && !pet.stageNapping();
  // The goodbye: shown on the last pass, and now the night window has started (pet.night(), though the pet may
  // sleep already: only a nap or a dozing screen is "something else") or the animal's day has rolled over. It only
  // plays if it is on screen in the Grove right now, else it just hides below.
  const bool seen = s_visSeen.kind != today::Scene::None && s_visSeen.slot == slot && (int32_t)(now - s_visSeen.at) < (int32_t)VISITOR_SEEN_MS;
  if (seen && onShow && !pet.napping() && !pet.stageNapping() && !s_dozing) {
    const bool newDay = today_save::rec(slot).day != s_visSeen.day || groveToday() > s_visSeen.day;
    if (pet.night() || newDay) visitorBye(now, slot, s_visSeen.kind, s_visSeen.day, pet.night() ? "night" : "new day");
  }
  visitor_view::want(show ? due : today::Scene::None);   // (not while it says goodbye: ui/visitor lets it finish)
  if (show) {
    s_visSeen.kind = due;
    s_visSeen.slot = (int8_t)slot;
    s_visSeen.day = today_save::rec(slot).day;
    s_visSeen.at = now;
  } else {
    s_visSeen.kind = today::Scene::None;
  }
  if (!s_meet.pending) return;
  int vx, vy;
  if ((int32_t)(now - s_meet.at) >= (int32_t)VISITOR_GAZE_MS) { s_meet = Meeting(); return; }
  if (visitor_view::centre(vx, vy)) pet_view::lookAt(vx, vy, pet_view::LOOK_PROP);
}

// --- the day's weather (fresh-days-and-wardrobe D7; daily-surprises "Weather") ---
// On a wet or wind day the Grove shows its weather while the active hatched, named animal's fixed, open day lasts,
// outside the night window (pet.night(), as the visitor): ui::setWeather puts the rain, the snow or the blown leaves
// in place of the season's drift (its horizon props stay; pauseAmbient holds it indoors), doubles the grass sway on
// a wind day, and lays the puddle or snow pile. Wet is a snow day only with a known date in the snow season
// (decor's date, the 'J' debug override included); without a clock it is always rain. Weather changes no need.
static today::Weather weatherDue() {
  const int slot = activeSpeciesIndex();
  if (slot < 0 || slot >= CARE_SLOTS) return today::Weather::None;
  const life::LifeRec& lr = activeLife();
  if (lr.kind != (uint8_t)life::Kind::Hatched || !life::named(lr)) return today::Weather::None;
  const today::TodayRec& r = today_save::rec(slot);
  if (!r.scene || groveToday() > r.day || pet.night()) return today::Weather::None;
  return today::weatherOf((today::Scene)r.scene, decor::snowSeason(), decor::dateKnown());
}

// The home town's weather, hour by hour (real-weather D8): exactly what forecast::look says, once a second. Without a
// forecast for this moment, the random weather above, with the usual clouds.
static time_t s_lookAt = 0;
static void weatherOff() {           // an egg, or a pet without a name yet
  s_lookAt = 0;
  ui::setSky(ui::Cover::Few, false);
  decor::holdSnow(false);
  ui::setWeather(today::Weather::None);
}
static void weatherTick() {
  using today::Weather; using grove_view::Wet; using forecast::Sky;
  static bool s_lookNight = false;
  const forecast::Forecast* f = forecastNow();
  if (!f) {
    s_lookAt = 0;
    ui::setSky(ui::Cover::Few, false);
    decor::holdSnow(false);
    ui::setWeather(weatherDue());
    return;
  }
  const time_t now = time(nullptr);
  if (now == s_lookAt && pet.night() == s_lookNight) return;
  s_lookAt = now;
  s_lookNight = pet.night();
  struct tm lt;
  localtime_r(&now, &lt);
  const int minute = lt.tm_hour * 60 + lt.tm_min;
  const forecast::Look l = forecast::look(*f, now, tzOffsetMinutes(), grove::DAY_START_MIN, s_lookNight, minute >= s_riseMin && minute < s_setMin);
  ui::setSky(l.sky == Sky::Clear ? ui::Cover::Clear : l.sky == Sky::Few ? ui::Cover::Few : ui::Cover::Overcast, l.rainbow);
  decor::holdSnow(true);
  ui::setWeather(l.falling ? (l.sky == Sky::Snow ? Weather::Snow : Weather::Rain) : l.blowing ? Weather::Wind : Weather::None, l.windy,
                 l.pile ? Wet::Pile : l.puddle ? Wet::Puddle : Wet::None);
}

// A tap on the puddle or snow pile: an awake, well, idle pet at home goes there on the pond's splash visit, counted
// as a quick play exactly like an unlock visit (no idea: today's pond idea is the pond); otherwise the puddle only
// ripples, the pile only puffs, with a few drops or flakes.
static void onPuddleTap(uint32_t now) {
  const Rect r = grove_view::puddleRect();
  if (!r.w) return;
  const bool pile = grove_view::wet() == grove_view::Wet::Pile;
  const char* name = pile ? "snow pile" : "puddle";
  const char* why = pet_view::visiting() ? "on a visit" : grovePlayRefusal(true);
  if (!why) {
    const Rect pb = stagePetBox();
    const int reach = play::visitReach(pb.x, pb.w, r.x + r.w / 2, SCR_W, play_tune::VISIT_REACH_MAX);
    const unsigned fun0 = pet.fun();
    careStar(grove::CARE_PLAY, (uint8_t)fun0);    // a quick play, as an unlock visit (D11)
    pet.play();
    careNote(life::CareKind::Play);
    updateGiraffe(shownEmotion());
    if (pet_view::visit(play::Visit::Pond, reach, now)) {
      s_gv.on = true; s_gv.puddle = true; s_gv.visitor = false; s_gv.reach = reach; s_gv.start = now;
      int hw = 0;
      if (!petHeadAnchor(s_gv.homeX, s_gv.homeY, hw)) s_gv.homeX = s_gv.homeY = 0;
      Serial.printf("[grove] visit %s start: reach %+d (pet box x %d-%d), Fun %u -> %u\n", name, reach, pb.x, pb.x + pb.w - 1, fun0,
                    (unsigned)pet.fun());
      return;
    }
    why = "the rig refused";
  }
  grove_view::reactPuddle(now);
  fx::burst(pile ? fx::Particle::Flake : fx::Particle::Drop, r.x + r.w / 2, r.y + 2, 3, 18, fx::Motion::Rise);
  Serial.printf("[grove] tap %s: %s, the %s only %s\n", name, why, name, pile ? "puffs" : "ripples");
}

static void onGroveTap(int what, int flower) {
  const uint32_t now = millis();
  if (what == grove_view::TAP_VISITOR) { onVisitorTap(now); return; }   // the visitor first (D7)
  if (what == grove_view::TAP_PUDDLE) { onPuddleTap(now); return; }
  if (what == grove_view::TAP_BALL) { onBallTap(now); return; }
  if (what < 0 || what >= grove::UNLOCK_COUNT) return;
  const grove::Unlock u = (grove::Unlock)what;
  if (u == grove::UNLOCK_FLOWERS) {               // a flower only wiggles (changes nothing)
    grove_view::react(u, now, flower);
    Serial.printf("[grove] tap flower %d: wiggle\n", flower);
    return;
  }
  const char* why = pet_view::visiting() ? "on a visit" : grovePlayRefusal(true);
  if (!why) {
    const Rect pb = stagePetBox(), r = grove_view::rect(u);
    const int reach = play::visitReach(pb.x, pb.w, r.x + r.w / 2, SCR_W,
                                       u == grove::UNLOCK_SWING ? play_tune::VISIT_REACH_SWING : play_tune::VISIT_REACH_MAX);
    const unsigned fun0 = pet.fun();
    careStar(grove::CARE_PLAY, (uint8_t)fun0);    // a visit is a quick play (D11): the play star, Fun + weight burn
    pet.play();
    careNote(life::CareKind::Play);
    updateGiraffe(shownEmotion());                // a tic or idle look ends: the visit owns the pet
    if (pet_view::visit(visitKind(u), reach, now)) {
      s_gv.on = true; s_gv.puddle = false; s_gv.visitor = false; s_gv.u = u; s_gv.reach = reach; s_gv.start = now;
      int hw = 0;
      if (!petHeadAnchor(s_gv.homeX, s_gv.homeY, hw)) s_gv.homeX = s_gv.homeY = 0;
      Serial.printf("[grove] visit %s start: reach %+d (pet box x %d-%d), Fun %u -> %u\n", play::visitName(visitKind(u)), reach,
                    pb.x, pb.x + pb.w - 1, fun0, (unsigned)pet.fun());
      todayNote(u == grove::UNLOCK_POND ? today::CareEvent::VisitPond : u == grove::UNLOCK_SWING ? today::CareEvent::VisitSwing
                                                                                                : today::CareEvent::VisitTreehouse);
      return;
    }
    why = "the rig refused";
  }
  grove_view::react(u, now);                      // the pet can't come: the unlock only reacts
  Serial.printf("[grove] tap %s: %s, the %s only reacts\n", UNLOCK_NAME[u], why, UNLOCK_NAME[u]);
}

// Once a pass (after the modal returns, before the pose writer): end a visit that is over, cut one short when
// something needs the pet (it is back on its spot at once; a visitor's moment also when the night window starts or the
// visitor is gone), and point the eyes at the unlock, puddle or visitor while it plays.
static void visitTick(uint32_t now, bool home) {
  if (s_gv.checkHome) { s_gv.checkHome = false; visitLog("back on its spot"); }
  if (!s_gv.on) return;
  if (!pet_view::visiting()) { visitEnded(now, "done"); return; }   // over (or dropped by a swap / hiding)
  const char* why = !home || s_eggOn ? "left home" : s_mode != Mode::Normal ? "a mode started"
                  : rooms::current() != rooms::GROVE ? "room changed" : eat.active ? "eating" : play_.active ? "a play started"
                  : cln.active ? "cleaning" : petAsleep() || pet.stageNapping() ? "asleep" : pet.sick() ? "sick"
                  : s_party.active ? "party" : !pet_view::visible() ? "hidden" : nullptr;
  int vx = 0, vy = 0;
  const bool visitorThere = s_gv.visitor && !visitor_view::leaving() && visitor_view::centre(vx, vy);
  // A moment needs its visitor: the night window cuts it short first (this runs before visitorTick, so the goodbye
  // finds the visitor free, D5); a new day, the '/' or '{' key, or a hide ends it too.
  if (!why && s_gv.visitor) why = pet.night() ? "night" : !visitorThere ? "the visitor left" : nullptr;
  if (why) {
    pet_view::cancelVisit();
    char b[40];
    snprintf(b, sizeof(b), "cut short (%s)", why);
    visitEnded(now, b);
    s_gv.checkHome = true;
    return;
  }
  const uint32_t t = now - s_gv.start;
  if (t < 750 || t >= 2250) return;               // the play window: the eyes on what it plays with
  if (s_gv.visitor) { pet_view::lookAt(vx, vy, pet_view::LOOK_PROP); return; }   // the visitor's middle, wherever it is
  int gx, gy;
  if (grove_view::tapPoint(s_gv.puddle ? grove_view::TAP_PUDDLE : s_gv.u, -1, gx, gy)) pet_view::lookAt(gx, gy, pet_view::LOOK_PROP);
}

// The visit's play started (its POSE_ARRIVE key): the unlock reacts in sync (the swing sways, the pond ripples
// and splashes, the treehouse's window lights up) and the play's stars burst, as for a quick play.
static void visitArrived(uint32_t now) {
  if (!s_gv.on) return;
  if (s_gv.puddle) {                               // the splash: the puddle ripples (the pile puffs), drops or flakes fly
    grove_view::reactPuddle(now);
    const Rect r = grove_view::puddleRect();
    if (r.w) fx::burst(grove_view::wet() == grove_view::Wet::Pile ? fx::Particle::Flake : fx::Particle::Drop, r.x + r.w / 2, r.y + 2, 5,
                       30, fx::Motion::Rise);
    rewardFor(Reward::Play);
    visitLog("arrived");
    return;
  }
  if (s_gv.visitor) {                              // the moment together: the pet's hearts (in place of the play's stars:
    int hx = 160, hy = 90, hw = 0;                 // the fx pool is 8, and the spec's moment is "with hearts")
    headForFx(hx, hy, hw);
    fx::burst(fx::Particle::Heart, hx, hy, 5, 40);
    visitLog("arrived");
    return;
  }
  grove_view::react(s_gv.u, now);
  if (s_gv.u == grove::UNLOCK_POND) {
    const Rect r = grove_view::rect(grove::UNLOCK_POND);
    fx::burst(fx::Particle::Spark, r.x + r.w / 2, r.y + 2, 4, 20, fx::Motion::Up);   // droplets
  }
  rewardFor(Reward::Play);
  visitLog("arrived");
}

// Show-off tricks (D11): in the Grove, a happy, awake, idle pet at home that knows a trick does one on its own,
// 45-90 s after the last touch or show-off. Never indoors, never while a bubble shows, never once the doze began.
// If one is due while something is going on it waits (no re-roll), so a 2-minute idle stretch always sees one
// before the doze (150 s). It gives nothing, and it is not activity (the doze still comes).
static uint32_t s_showOffAt = 0;        // when the next one is due (0 = not armed yet)
static uint32_t s_showOffTouch = 0;     // the s_lastInteract it was armed from
static void showOffArm(uint32_t from) {
  s_showOffAt = from + play_tune::SHOWOFF_MIN_MS + esp_random() % (play_tune::SHOWOFF_MAX_MS - play_tune::SHOWOFF_MIN_MS + 1);
  if (!s_showOffAt) s_showOffAt = 1;
}
static void showOffTick(uint32_t now, bool home) {
  if (!s_showOffAt || s_lastInteract != s_showOffTouch) {   // any touch (or key) restarts the wait
    s_showOffTouch = s_lastInteract;
    showOffArm(now);
  }
  if ((int32_t)(now - s_showOffAt) < 0) return;
  if (!home || rooms::current() != rooms::GROVE || s_dark || s_dozing || s_bubble.active || fx::speaking() ||
      shownEmotion() != Emotion::Happy || grovePlayRefusal(false) || !play_save::rec(activeSpeciesIndex()).tricks)
    return;
  if (performTrick(now)) Serial.printf("[play] show-off in the Grove (%u s after the last touch)\n", (unsigned)((now - s_lastInteract) / 1000));
  showOffArm(now);
}

// Once a pass, after the party gate: the idea's reaction. Phase 0 waits until the pet is home, awake, visible,
// in Normal mode and free (no visit, trick, meal, play, clean-up, party, banner), then plays a heart burst at
// its head, the dance (shown through pet_view's trick overlay, not learned: no play point, no trick bit) and
// "%s is zo blij!", with "Een cadeautje voor %s!" queued behind it. Phase 1 pops the piece on as the happy
// banner leaves.
static void ideaJoyTick(uint32_t now, bool home) {
  IdeaJoy& j = s_ideaJoy;
  if (!j.pending) return;
  if (j.slot != activeSpeciesIndex()) {          // swapped away: its piece is in its record and goes on at the swap back
    Serial.println("[today] idea reaction dropped (another animal)");
    j = IdeaJoy();
    return;
  }
  if (j.phase == 0) {
    const bool ready = home && s_mode == Mode::Normal && pet.presence() == Presence::Home && pet_view::visible() &&
                       !s_eggOn && !s_pickerOpen && !namepad::isOpen() && !petAsleep() && !pet.stageNapping() &&
                       !s_gv.on && !pet_view::tricking() && !eat.active && !play_.active && !cln.active &&
                       !s_party.active && !fx::bannerBusy() &&
                       (j.happy || (!s_dark && !s_dimmed));   // a care present waits for a lit screen (it may wait hours)
    if (!ready) {
      // A care present (also an idea's present whose dance timed out) waits as long as it takes (a tuck-in earns
      // the nightcap, so its present shows in the morning): it has no dance that would look odd later. Every wait
      // above ends by itself, and nothing in it waits for ideaJoyBusy(). A swap or a restart drops the show, never
      // the piece.
      if (!j.happy) return;
      if (now - j.since >= IDEA_JOY_WAIT_MS) {
        if (j.piece != life::Piece::None) {      // a present still comes: no dance, but its banner and pop, as a care present
          Serial.println("[today] idea reaction dropped (the pet stayed busy), its present waits");
          j.happy = false;
          return;
        }
        Serial.println("[today] idea reaction dropped (the pet stayed busy)");
        j = IdeaJoy();
      }
      return;
    }
    const life::LifeRec& lr = activeLife();
    const char* name = life::named(lr) ? lr.name : activeSpecies().displayName;
    char b[48];
    if (!j.happy) {                              // a care present only: its banner now, the pop as it shows
      snprintf(b, sizeof(b), tr(TextId::IdeaPresent), name);
      fx::banner(b, fx::Burst::Stars);
      Serial.printf("[wardrobe] care present: banner, piece %u\n", (unsigned)j.piece);
      j.phase = 1;
      return;
    }
    int hx = 160, hy = 90, hw = 0;
    headForFx(hx, hy, hw);
    fx::burst(fx::Particle::Heart, hx, hy, 5, 44);
    const bool danced = pet_view::trick(play::Trick::Dance, now);
    snprintf(b, sizeof(b), tr(TextId::IdeaHappy), name);
    fx::banner(b);
    if (j.piece != life::Piece::None) {
      snprintf(b, sizeof(b), tr(TextId::IdeaPresent), name);
      fx::banner(b, fx::Burst::Stars);
    }
    Serial.printf("[today] idea reaction: hearts, dance %s, banner%s\n", danced ? "on" : "refused",
                  j.piece != life::Piece::None ? "s happy + present" : " happy");
    if (j.piece == life::Piece::None) { j = IdeaJoy(); return; }
    j.phase = 1;
    return;
  }
  if (fx::bannerCount() <= 1) {                  // the happy banner has left (or there was none): the present's shows now
    gift::wear(activeWornPiece(), now, true);
    Serial.printf("[today] %s present: piece %u on\n", j.happy ? "idea" : "care", (unsigned)j.piece);
    j = IdeaJoy();
  }
}

// --- shortcuts to the room that helps (grove-and-rooms D7) ---
// A tap on a wish bubble or on a heart meter moves to the room that fixes it. It performs no care action
// and does nothing while navAllowed() is false; already in that room: nothing either. It is the child's own
// choice, so the room's name shows in the badge like after a tab tap (rooms::goByChoice).
static void shortcutTo(int room, const char* kind, const char* what) {
  if (!navAllowed()) { Serial.printf("[rooms] shortcut %s %s ignored: nav off\n", kind, what); return; }
  if (rooms::current() == room) { Serial.printf("[rooms] shortcut %s %s: already in %d\n", kind, what, room); return; }
  Serial.printf("[rooms] shortcut %s %s -> %d\n", kind, what, room);
  rooms::goByChoice(room);
}

// The wish bubble's touch target (anim::buildThoughtTap, shown only for a wish or today's idea): food and drink
// to the Kitchen, the ball to the Games corner, soap and medicine to the Bathroom; an idea to the room where it
// can happen (ideaRoom), starting nothing there. A rub that lifted and pressed again over the bubble is still a
// cuddle (the bridge window), never a shortcut.
static void onWishTap() {
  const Wish w = s_bubble.what;
  if (!s_bubble.active || (w == Wish::None && !s_bubble.idea)) return;
  const bool idea = w == Wish::None;
  const char* what = idea ? today::ideaName(s_bubble.idea) : WISH_NAME[(int)w];
  if (s_cdDown || s_cdSession) { Serial.printf("[rooms] shortcut %s %s ignored: a cuddle is going on\n", idea ? "idea" : "wish", what); return; }
  if (idea) {
    const int room = ideaRoom((today::Idea)s_bubble.idea);
    if (room < 0) { Serial.printf("[rooms] shortcut idea %s: stays\n", what); return; }
    shortcutTo(room, "idea", what);
    return;
  }
  const int room = (w == Wish::Food || w == Wish::Drink) ? rooms::KITCHEN : w == Wish::Play ? rooms::GAMES : rooms::BATHROOM;
  shortcutTo(room, "wish", WISH_NAME[(int)w]);
}

// A heart meter (hud::onMeterTap): 0 tummy and 1 drink to the Kitchen, 2 fun to the Games corner, 3 clean
// to the Bathroom.
static void onMeterTap(int meter) {
  if (meter < 0 || meter > 3) return;
  shortcutTo(METER_ROOM[meter], "meter", METER_NAME[meter]);
}

#ifdef DEBUG_KEYS
// DEBUG_KEYS '*' then '0'..'5': a synthetic tap (LVGL's real pointer path) on the thought bubble's centre (0: a
// wish or a daydream, whatever shows), a meter's touch area (1 tummy, 2 drink, 3 fun, 4 clean) or the name (5).
static bool s_dbgShortKey = false;
static void dbgShortcutTap(int k) {
  int x = 30, y = hud::TAP_H / 2;   // 5: the name, at the top left
  if (k == 0) {
    if (!anim::thoughtCentre(x, y)) { Serial.println("[rooms] debug tap: no thought bubble shown"); return; }
    Serial.printf("[rooms] debug tap on the thought bubble (%s%s)\n", s_bubble.morning ? "morning dream " : s_bubble.plug ? "plug"
                  : s_bubble.what != Wish::None ? WISH_NAME[(int)s_bubble.what] : s_bubble.idea ? "idea " : "daydream",
                  s_bubble.morning ? morningDreamName(s_bubble) : s_bubble.idea && !s_bubble.plug ? today::ideaName(s_bubble.idea) : "");
  } else if (k <= 4) {
    hud::debugMeterCentre(k - 1, x, y);
  }
  dbgTap(x, y);
}
// DEBUG_KEYS '~' then '0'..'4': a synthetic tap on the grove's ball (0), the first flower (1), the pond (2), the
// swing (3) or the treehouse's hut (4), through LVGL's real pointer path; '5' taps the pet's middle (a trick or a
// hop); '6' taps the day's visitor and '7' the wet day's puddle / snow pile (fresh-days-and-wardrobe D7); '8' clears the active animal's star pacing
// (grove-steady-care D7); '9' toggles the no-star mode (careStar earns nothing, RAM only).
static bool s_dbgGroveKey = false;
static void dbgGroveTap(int k) {
  if (k == 6 || k == 7) {
    const int what = k == 6 ? grove_view::TAP_VISITOR : grove_view::TAP_PUDDLE;
    const char* nm = k == 6 ? "visitor" : "puddle";
    int x, y;
    if (!grove_view::tapPoint(what, 0, x, y)) { Serial.printf("[grove] debug tap %s: not shown\n", nm); return; }
    Serial.printf("[grove] debug tap %s at %d,%d\n", nm, x, y);
    dbgTap(x, y);
    return;
  }
  if (k == 5) {
    const Rect pb = stagePetBox();
    Serial.printf("[grove] debug tap the pet at %d,%d (room %d)\n", pb.x + pb.w / 2, pb.y + pb.h / 2, rooms::current());
    dbgTap(pb.x + pb.w / 2, pb.y + pb.h / 2);
    return;
  }
  if (k == 8) {
    const int slot = activeSpeciesIndex();
    if (slot >= 0 && slot < CARE_SLOTS) s_pacing[slot] = grove::Pacing{};
    Serial.println("[grove] DEBUG pacing cleared");
    return;
  }
  if (k == 9) { s_dbgNoStar = !s_dbgNoStar; Serial.printf("[grove] DEBUG no-star mode %s\n", s_dbgNoStar ? "on" : "off"); return; }
  static const char* const NAME[5] = {"ball", "flower", "pond", "swing", "treehouse"};
  const int what = k == 0 ? grove_view::TAP_BALL : k - 1;
  int x, y;
  if (!grove_view::tapPoint(what, 0, x, y)) { Serial.printf("[grove] debug tap %s: not shown\n", NAME[k]); return; }
  Serial.printf("[grove] debug tap %s at %d,%d\n", NAME[k], x, y);
  dbgTap(x, y);
}
// DEBUG_KEYS '@': a synthetic tap on the Grove's star bar (one target, grove-steady-care D6), through LVGL's real
// pointer path.
static void dbgStarTap() {
  if (!groveBarShown()) { Serial.println("[grove] debug tap star bar: the Grove's stars are not shown"); return; }
  const Rect r = stars::rect();
  Serial.printf("[grove] debug tap star bar, box %d,%d %dx%d\n", r.x, r.y, r.w, r.h);
  dbgTap(r.x + r.w / 2, r.y + r.h / 2);
}
#endif

// The room bars (candy-redesign D5, grove-and-rooms D3): one list, each button tagged with its room's
// page (page = rooms::Room) and listed left to right; ids are ui::Btn. The Grove has two pages: home
// (the star widget's strip, then animals) and away (call-home, animals); the animals button sits on both.
static const int PAGE_GROVE_AWAY = rooms::COUNT;
static const int STAR_STRIP_W = stars::W;   // the Grove's six-star bar, one target (grove-steady-care D6): ui/stars
static const ActionDef ACTIONS[] = {
  {ui::BTN_FEED,    &icon_bowl,     theme::MINT,      true,  actionbar::onPage(rooms::KITCHEN)},   // rests after a meal (need-pacing D4)
  {ui::BTN_DRINK,   &icon_drop,     theme::SKY_CANDY, true,  actionbar::onPage(rooms::KITCHEN)},   // rests after a drink
  {ui::BTN_SNACK,   &icon_treat,    theme::PEACH,     false, actionbar::onPage(rooms::KITCHEN)},   // always offered at home
  {ui::BTN_CLEAN,   &icon_soap,     theme::LAVENDER,  false, actionbar::onPage(rooms::BATHROOM)},  // the sponge bath
  {ui::BTN_MEDS,    &icon_medicine, theme::PEACH,     false, actionbar::onPage(rooms::BATHROOM)},  // not now while well
  {ui::BTN_BEDTIME, &icon_moon,     theme::PEACH,     false, actionbar::onPage(rooms::BEDROOM)},   // not now outside the night window / tucked in
  {ui::BTN_BOOK,    &icon_book,     theme::SUN,       false, actionbar::onPage(rooms::BEDROOM)},   // starts reading
  {ui::BTN_WARDROBE, &icon_hanger,  theme::LAVENDER,  false, actionbar::onPage(rooms::BEDROOM)},   // opens the wardrobe; not now without a piece / asleep / away
  {ui::BTN_CATCH,   &icon_catch,    theme::MINT,      false, actionbar::onPage(rooms::GAMES)},
  {ui::BTN_MEMORY,  &icon_memory,   theme::SKY_CANDY, false, actionbar::onPage(rooms::GAMES)},
  {ui::BTN_QUICK,   &icon_ball,     theme::PLAY_PINK, false, actionbar::onPage(rooms::GAMES)},     // the short play rotation
  {ui::BTN_HOME,    &icon_house,    theme::PEACH,     false, actionbar::onPage(PAGE_GROVE_AWAY)},
  {ui::BTN_ANIMALS, nullptr,        theme::PINK,      false, (uint8_t)(actionbar::onPage(rooms::GROVE) | actionbar::onPage(PAGE_GROVE_AWAY)), true},   // the face: animalsFace(); carries the marker dot (applyStatus)
};

// The bar follows the room, and the Grove's page follows the pet (away / school -> call-home). Called
// from every room change, every roomsSync() and at boot; actionbar touches LVGL only on a page change.
static void barSync() {
  const int room = rooms::current();
  actionbar::setPage(room == rooms::GROVE && pet.presence() != Presence::Home ? PAGE_GROVE_AWAY : room);
}

// The animals button shows the active animal's face, built from its parts like the picker tiles
// (rig/face_icon). Rebuilt at boot and after a swap only (a few image objects, never per frame).
static void animalsFace() {
  static lv_obj_t* face = nullptr;
  lv_obj_t* c = actionbar::circle(ui::BTN_ANIMALS);
  if (!c) return;
  if (face) { lv_obj_delete(face); face = nullptr; }
  face = buildFaceIcon(c, activeSpecies().parts, 28);
  if (face) lv_obj_align(face, LV_ALIGN_CENTER, 0, -1);   // the 3 px rim sits below the optical centre
}

// The Games corner's buttons (mini-games "Play menu": no panel). Only while home and hatched (the corner
// isn't reachable otherwise); a tucked-in sleeper answers with the sleepy bubble and nothing starts; a sick
// pet can play. Quick play is the old PLAY: the next short animation + one play.
static void onCornerButton(int b, uint32_t now) {
  if (pet.presence() != Presence::Home || s_eggOn) return;
  if (pet.nightSleeping()) {
    fx::say(&icon_moon, tr(TextId::PlaySleeping));
    Serial.printf("[play] corner button %d: asleep, nothing starts\n", b);
    return;
  }
  if (b == ui::BTN_QUICK) {
    careStar(grove::CARE_PLAY, pet.fun());        // quick play: Fun before; the pop first, the play's stars after
    pet.play(); startPlay(now); rewardFor(Reward::Play);
    careNote(life::CareKind::Play);
    Serial.printf("[play] quick play kind %d\n", play_.kind);
    return;
  }
  setMode(b == ui::BTN_CATCH ? Mode::Catch : Mode::Memory);
}
// Hook (groups 6-7): a game round that counted calls careNote(life::CareKind::Play) before this.
static void onGameClose() { setMode(Mode::Normal); holdTouch(); }   // (starting a game does not hold: catch steers with that finger)

// --- the two games (play-and-games groups 6-7) ---
static void petFeetHook(bool on, int x, int y) { pet_view::setFeetOverride(on, x, y); }
static bool petMouthHook(int& mx, int& my, int& hw) {
  if (!pet_view::visible()) return false;
  const SpeciesAnchors a = pet_view::anchors();
  int hx, hy, half;
  mx = a.mouthX; my = a.mouthY;
  hw = petHeadAnchor(hx, hy, half) ? half : 36;
  return true;
}
static void petMouthOpenHook() { pet_view::mouthCue(pet_view::Mouth::Open); }

static void gameStart(Mode m) {
  const uint32_t now = millis();
  logHeap(m == Mode::Catch ? "catch start" : "memory start");
  if (m == Mode::Catch) {
    int fw = 0, fh = 0;
    const lv_image_dsc_t* food = anim::foodImage(&fw, &fh);
    if (!food) Serial.printf("[play] %s has no food art: catch drops stars only\n", activeSpecies().name);
    static const catch_game::PetHooks hooks = {petFeetHook, petMouthHook, petMouthOpenHook};
    catch_game::start(now, hooks, food, fw, fh, (int)(s_bodyScale * 256.f + 0.5f), esp_random());
  } else {
    const PartSet* sets[8];
    int n = 0;
    for (int i = 0; i < speciesCount() && n < 8; i++)
      if (speciesAt(i).parts) sets[n++] = speciesAt(i).parts;
    memory_game::start(lv_screen_active(), sets, n, now, esp_random());
    draw::show(ui::sceneRoot(), false);   // the board covers the scene: skip drawing it (restored in gameFinish)
  }
}

static void gameFinish(Mode m) {
  const uint32_t now = millis();
  int n;
  bool full = false;
  if (m == Mode::Catch) { n = catch_game::count(); catch_game::stop(); }
  else {
    n = memory_game::pairsFound();
    full = memory_game::complete();
    memory_game::stop();
    draw::show(ui::sceneRoot(), true);
    ui::repaint();
  }
  logHeap(m == Mode::Catch ? "catch end" : "memory end");
  if (s_gameNoResult) {                           // the dark stop (battery-awareness D6, setup-deep-sleep D6): closed, nothing counted
    const play_save::Rec& r = play_save::rec(activeSpeciesIndex());
    Serial.printf("[play] %s closed by the %s stop: %d not counted -> pts=%u best=%u (unchanged)\n",
                  m == Mode::Catch ? "catch" : "memory", s_darkStopWhy == DarkWhy::Empty ? "empty" : "boot", n,
                  (unsigned)r.points, (unsigned)r.bestCatch);
    return;
  }
  if (n <= 0) {                                   // nothing caught / found: no play, no failure
    Serial.printf("[play] %s: nothing -> no play\n", m == Mode::Catch ? "catch" : "memory");
    fx::say(&icon_ball, tr(TextId::PlayTryAgain));
    return;
  }
  careStar(grove::CARE_PLAY, pet.fun());          // a counted round, Fun before: before the result's bursts take the pool
  pet.play();                                     // Fun up, weight burn (care rules)
  careNote(life::CareKind::Play);                 // a counted round feeds the style (hatch-and-grow 6.1)
  s_happyUntil = now + 1500;
  play_save::Rec& r = addPlayPoint();
  char b[48];
  if (m == Mode::Catch) {
    const bool best = play::updateBest(r.bestCatch, n);
    if (best) play_save::writeNow();
    snprintf(b, sizeof(b), tr(TextId::PlayCaught), n);
    if (best) {
      const size_t l = strlen(b);
      snprintf(b + l, sizeof(b) - l, " %s", tr(TextId::PlayNewBest));
    }
    fx::banner(b, fx::Burst::Stars);
    Serial.printf("[play] catch %d%s -> pts=%u best=%u\n", n, best ? " (new best)" : "", (unsigned)r.points, (unsigned)r.bestCatch);
  } else {
    if (full) fx::banner(tr(TextId::PlayAllPairs), fx::Burst::Hearts);
    else { const SpeciesAnchors a = pet_view::anchors(); fx::burst(fx::Particle::Heart, a.mouthX, a.mouthY - 6, 2, 30); }
    Serial.printf("[play] memory %d pair(s)%s -> pts=%u\n", n, full ? " (all)" : "", (unsigned)r.points);
  }
  todayNote(m == Mode::Catch ? today::CareEvent::CatchGame : today::CareEvent::MemoryGame);   // >= 1 catch / pair (D5)
  if (s_freshTricks) announceTricks(now);                          // the new trick, performed once
  else performTrick(now);                                          // else a known one, if any (D9: a happy pet shows off)
}

// The bedtime lamp: lays the blanket if needed (bedtime did), tucks the pet in, lights out after the tap lifts.
static void onLamp() {
  const bool firstTuck = !pet.tucked();                       // the night's first tuck-in earns the star (D2)
  pet.tuckIn();
  if (pet.tucked()) careStar(grove::CARE_TUCK, 0, firstTuck); // a tuck-in: only at night (Pet::tuckIn)
  if (pet.tucked()) s_lightsOutPending = true;
  if (firstTuck && pet.tucked() && !pet.state().missedBedtime) careNote(life::CareKind::TuckIn);   // within the bedtime hour; a re-tuck after a night wake counts once
  logCare("tuck-in");
  setMode(Mode::Normal);                                      // closes bedtime ...
  bedtime::showSleeping(pet.tucked() && pet.nightSleeping(), stagePetBox());   // ... the blanket stays on the sleeping pet
}

// The rest a button obeys (need-pacing D4): FEED and DRINK each have their own, per animal (the shown one's);
// every other button, the snack included, never rests.
static Rest* restFor(int b) {
  const int i = activeSpeciesIndex();
  if (i < 0 || i >= CARE_SLOTS) return nullptr;
  if (b == ui::BTN_FEED) return &s_feedRest[i];
  if (b == ui::BTN_DRINK) return &s_drinkRest[i];
  return nullptr;
}

// Call the pet home (the house button and the debug key H). From school every animal comes home (the child is
// home); from grandma's only this one (D4), with a welcome (welcome-home D3). The presence is read again after
// the call: in school hours a pet from grandma's goes straight on to school, and gets no welcome (D4).
static void callPetHome() {
  const Presence from = pet.presence();
  pet.callHome();
  logCare("home");
  if (from == Presence::School) { s_herd.callHomeFromSchool(); logHerd("home from school"); }
  if (from == Presence::Grandma && pet.presence() == Presence::Home) {
    fx::banner(tr(TextId::HomeFromGrandma), fx::Burst::Hearts);
    Serial.println("[care] welcome home from grandma's: banner");
  }
}

// One handler for every room button (LV_EVENT_PRESSED = the press edge): care actions, the games, the
// BOOK read, call-home and the animals. While away only the Grove's away page is shown (call-home, animals).
static void onButton(lv_event_t* e) {
  const int b = (int)(intptr_t)lv_event_get_user_data(e);
  const uint32_t now = millis();
  if (s_pickerOpen) return;
  Serial.printf("[bar] press %d (page %d)\n", b, actionbar::page());
  // "Not now" (grove-and-rooms D3): a pale button only wiggles, and the pet says why with a picture (a sun:
  // not bedtime yet; a moon: already tucked in and asleep; a heart: I feel fine). No bath end, nothing else.
  if (!actionbar::available((uint8_t)b)) {
    actionbar::nudge((uint8_t)b);
    if (b == ui::BTN_WARDROBE) { Serial.printf("[bar] %d not now (wardrobe)\n", b); return; }   // no picture: a pale wardrobe opens nothing
    const lv_image_dsc_t* why = b == ui::BTN_MEDS ? &icon_p_heart : pet.night() && pet.tucked() ? &icon_moon : &icon_sun;
    if (pet.presence() == Presence::Home && pet_view::visible()) fx::say(why);
    Serial.printf("[bar] %d not now (%s)\n", b, why == &icon_p_heart ? "heart" : why == &icon_moon ? "moon" : "sun");
    return;
  }
  if (b == ui::BTN_BEDTIME) {                          // opens bedtime (blanket + lamp, D4); pressing it again closes it
    setMode(s_mode == Mode::Bedtime ? Mode::Normal : Mode::Bedtime);
    return;
  }
  if (b == ui::BTN_WARDROBE) {                         // the wardrobe (D8); not over a party (its pop would go on behind the panel)
    if (!s_party.active && !s_eggOn && !namepad::isOpen()) setMode(Mode::Wardrobe);
    return;
  }
  if (b == ui::BTN_ANIMALS) {                          // one tap opens the picker, also while away (not in a mode / for an egg)
    if (s_mode == Mode::Normal && !s_eggOn && !namepad::isOpen()) openPicker();
    return;
  }
  // The resting gate (need-pacing D4): at home, a press on a resting FEED / DRINK button only
  // wiggles it - no bath end, no refusal bubble, no say.
  if (pet.presence() == Presence::Home) {
    const Rest* r = restFor(b);
    if (r && !r->ready(now)) { actionbar::nudge((uint8_t)b); return; }
  }
  if (b != ui::BTN_CLEAN) setMode(Mode::Normal);      // any other button ends a bath first, then acts (D2)
  if (b == ui::BTN_HOME) {                            // the one care button that works while away
    callPetHome();
    return;
  }
  if (pet.presence() != Presence::Home) return;
  switch (b) {
    case ui::BTN_BOOK:  startRead(false); return;     // instant on press, like the others; counted when it ends (books D3)
    case ui::BTN_FEED:                                // (resting gate above) -> refusal -> the meal -> its rest
      if (refused(Refuse::Meal)) return;
      wakeFromStageNap("care");
      {
        const uint8_t hunger0 = pet.hunger();         // the star reads Hunger before the meal (D2)
        if (pet.meal()) { if (Rest* r = restFor(ui::BTN_FEED)) r->start(now, FEED_REST_MS); startEat(now, (int)Consume::Food); rewardFor(Reward::Feed); logCare("meal"); careStar(grove::CARE_MEAL, hunger0); }
      }
      break;
    case ui::BTN_DRINK:
      if (refused(Refuse::Drink)) return;
      wakeFromStageNap("care");
      {
        const uint8_t thirst0 = pet.thirst();         // the star reads Thirst before the drink (D2)
        if (pet.drink()) { if (Rest* r = restFor(ui::BTN_DRINK)) r->start(now, DRINK_REST_MS); startEat(now, (int)Consume::Water); rewardFor(Reward::Drink); logCare("drink"); careStar(grove::CARE_DRINK, thirst0); }
      }
      break;
    case ui::BTN_SNACK:                               // never rests; a full tummy refuses it
      if (refused(Refuse::Snack)) break;
      if (pet.snack()) { startEat(now, (int)Consume::Snack); careNote(life::CareKind::Snack); logCare("snack"); }
      break;
    case ui::BTN_MEDS: pet.medicine(); logCare("medicine"); break;   // (offered only while sick)
    case ui::BTN_CLEAN: setMode(s_mode == Mode::Bath ? Mode::Normal : Mode::Bath); break;   // the sponge bath (D3); CLEAN again ends it
    case ui::BTN_CATCH:
    case ui::BTN_MEMORY:
    case ui::BTN_QUICK: onCornerButton(b, now); break;
  }
}

// Grown-ups' settings confirm -> Open (picker gear or BOOT, D13): persist the pet,
// then restart into settings mode. Leaving settings mode restarts into the pet.
static void openSettingsFromPet() {
  save::writeNow(pet);
  grove_save::flushIfDirty();
  setupmode::restartInto(setupmode::Intent::Settings);
}

// Display + touch bring-up, shared by the pet boot and setup mode (setupmode::Hooks).
static void displayBegin() {
  tft.init();                    // no TFT_BACKLIGHT_ON: init() leaves GPIO21 alone (power-saving D8)
  tft.setRotation(TFT_ROTATION); // landscape 320x240, upright (the only orientation)
  ledcAttach(TFT_BL, 5000, 8);
  backlight(0);                  // stays dark: lit only after the first frame (setup() end / setup mode)
  display::begin(tft);
}
static void touchBegin() {
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);
}

// Developer seed (first-time-setup D16): with SETUP_SKIP=1
// in .env and no stored settings, write the .env network/timezone/location as
// complete settings, so a dev board boots straight into the pet.
static void devSeed() {
#if defined(SETUP_SKIP) && SETUP_SKIP
  if (settings::present()) return;
  setup_rules::SetupValues v = setup_rules::emptyValues();
  strlcpy(v.ssid, SEED_WIFI_SSID, sizeof(v.ssid));
  strlcpy(v.pass, SEED_WIFI_PW, sizeof(v.pass));
  strlcpy(v.tzPosix, SEED_TZ, sizeof(v.tzPosix));
  v.lat100 = (int16_t)lroundf((float)SEED_LAT * 100.0f);
  v.lon100 = (int16_t)lroundf((float)SEED_LON * 100.0f);
  v.lang = UI_DEFAULT_LANG;
#ifdef SEED_LANG
  v.lang = (SEED_LANG[0] == 'e' || SEED_LANG[0] == 'E') ? UI_LANG_EN : UI_LANG_NL;
#endif
#ifdef SEED_CHILD_NAME
  strlcpy(v.childName, SEED_CHILD_NAME, sizeof(v.childName));
#endif
#ifdef SEED_BIRTHDAY      // "YYYY-MM-DD"
  { unsigned y = 0, m = 0, d = 0;
    if (sscanf(SEED_BIRTHDAY, "%u-%u-%u", &y, &m, &d) == 3) { v.birthYear = y; v.birthMonth = m; v.birthDay = d; } }
#endif
  if (settings::save(v) && settings::setSeeded(true) && settings::setComplete(true))
    Serial.println("[setup] settings: seeded from .env (SETUP_SKIP)");
#endif
}

// Which boots start with the screen dark (power-saving D8, "The screen never lights by itself at night"):
// the nightly time check (record), and an unexpected reset (panic, watchdog, brownout, an LVGL assert) inside the night
// window by the clock (synced, or kept: syncTime ran first). Power-on and settings restarts light.
static void decideDarkBoot() {
  const esp_reset_reason_t rr = esp_reset_reason();
  if (s_darkBoot == DarkBoot::None && s_timeSynced &&
      (s_swCrash || rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT ||
       rr == ESP_RST_BROWNOUT)) {
    const time_t t = time(nullptr);
    struct tm lt;
    localtime_r(&t, &lt);
    if (care::inNight(s_schedule, lt.tm_hour * 60 + lt.tm_min)) s_darkBoot = DarkBoot::NightReset;
  }
  if (s_darkBoot != DarkBoot::None && kNoSleep) {   // a POWER_NO_SLEEP build cannot stay dark: boot lit
    Serial.println("[power] dark boot skipped (POWER_NO_SLEEP)");
    s_darkBoot = DarkBoot::None;
  }
  if (s_darkBoot != DarkBoot::None)
    Serial.printf("[power] dark boot (%s, reset reason %d): the backlight stays 0\n",
                  s_darkBoot == DarkBoot::TimeCheck ? "time check"
                  : s_darkBoot == DarkBoot::ClockRetry ? "clock retry" : "reset at night", (int)rr);
}

// The boot "[care]" line: appended piecewise into a stack buffer and printed with println, because
// Serial.printf mallocs for any line over 64 chars and the heap is tight (docs/architecture.md §6).
static void careLogAdd(char* buf, size_t cap, size_t& pos, const char* fmt, ...) __attribute__((format(printf, 4, 5)));
static void careLogAdd(char* buf, size_t cap, size_t& pos, const char* fmt, ...) {
  if (pos >= cap - 1) return;
  va_list ap;
  va_start(ap, fmt);
  const int n = vsnprintf(buf + pos, cap - pos, fmt, ap);
  va_end(ap);
  if (n > 0) pos += (size_t)n < cap - pos ? (size_t)n : cap - pos - 1;
}

void setup() {
  // setup-deep-sleep D2: a deep-sleep wake keeps the pads held off; release them before they are driven.
  gpio_deep_sleep_hold_dis();
  for (gpio_num_t p : {GPIO_NUM_21, GPIO_NUM_22, GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_4}) gpio_hold_dis(p);
  // Backlight off FIRST (power-saving D8): nothing lights the panel before a frame is drawn. The
  // bootloader's ~0.3 s before this is out of firmware reach (GPIO21 floats there).
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, LOW);
  static const uint8_t RGB_LED[] = {22, 16, 17};  // the RGB LED (red, green, blue), common anode: high = off
  for (uint8_t p : RGB_LED) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  esp_register_shutdown_handler(battLedOffAtRestart);   // every esp_restart() ends a red blink pulse (D5)
  pinMode(4, OUTPUT);                  // IO4 is AUDIO_EN, the speaker amplifier's enable (low enables it):
  digitalWrite(4, HIGH);               // high = amplifier off (the pet is silent)
  Serial.begin(115200);
  logHeap("boot");
  takePowerRec();                      // the nightly time check's record (before anything restarts again)

  // Boot gate (first-time-setup D2), before anything heavy: no completed settings
  // or a request to open settings -> setup mode, which never builds the pet and
  // always leaves by restart.
  settings::begin();
  devSeed();
  setLanguage(settings::language() == UI_LANG_EN ? Lang::EN : Lang::NL);   // before any label is built (D12)
  Serial.printf("[setup] language %s\n", language() == Lang::EN ? "EN" : "NL");
  loadSchedule();
  const setupmode::Intent intent = setupmode::takeBootIntent();
  if (!settings::complete() || intent != setupmode::Intent::None) {
    static const setupmode::Hooks hw = {displayBegin, touchBegin, touchPoint, backlight, display::sleep};
    const bool firstTime = !settings::complete() || intent == setupmode::Intent::FirstTime;
    setupmode::run(hw, firstTime);
  }

  // Parts arena FIRST, while the heap is least fragmented: one 72,000 B block.
  s_arena = static_cast<uint8_t*>(malloc(ARENA_BYTES));
  if (!s_arena) Serial.println("[arena] !!! parts arena malloc FAILED — every part draws from flash");
  s_ballBuf = static_cast<uint8_t*>(malloc(BALL_BYTES));
  logHeap("arena + ball");


  // WiFi + NTP BEFORE LVGL: the WiFi driver needs ~55 KB of heap while it's up,
  // and it's only used this once (then switched off). Built after LVGL's object
  // tree, the driver failed to init its rx buffers.
#ifdef DEBUG_OFFLINE
  Serial.println("[daynight] DEBUG_OFFLINE: WiFi/NTP skipped (clock unknown)");
#else
  syncTime();             // one-shot NTP clock set (non-fatal)
  armClockRetry();        // failed with no kept clock: ask again later, dark (quiet restart)
#endif
  logHeap("wifi off");
  readBattery(battery::RUN_READINGS);   // Wi-Fi is off: a burst settles the level before the first lit frame (D2)
  if (s_battEmpty) Serial.println("[battery] empty at boot");   // D6 step 5: no first frame (setup() end)
  decideDarkBoot();       // after syncTime: the night is read from the (synced or kept) clock

  displayBegin();
  logHeap("lvgl display");

  // Persisted state (NVS): save::restore sets the ACTIVE species.
  save::begin();
  save::setClockKnown(s_timeSynced);   // every write stamps last-seen (0 while the clock is unknown)
  save::restore(pet);   // v2 (or a one-time v1 migration); a v1 dead=1 migrates to away
  const uint32_t lastSeenAtBoot = save::lastSeen();
  // Life records (own NVS key "life"): load, then reconcile the clock and recompute stages
  // BEFORE the catch-up below (which uses the stage's need rate). The catch-up is skipped while
  // the active record is not hatched (task 2.3).
  save::restoreLife(pet);
  // Wardrobe (fresh-days-and-wardrobe D1): own NVS key "wardrobe", right after the life records. New lives
  // (no or unknown "life" record) start with a fresh wardrobe too: a new egg owns nothing yet.
  wardrobe_save::begin();
  if (save::lifeFresh()) {
    for (int i = 0; i < speciesCount(); i++) wardrobe_save::clear(i);
    wardrobe_save::commit();
    Serial.println("[wardrobe] new lives -> every animal fresh");
  }
  for (int i = 0; i < speciesCount(); i++) wardrobe_save::log(i, save::lifeRec(i).gifts, "boot");
  // The day's surprise (fresh-days-and-wardrobe D1): own NVS key "today", after the wardrobe. The active
  // animal's day is looked at from loop() (todayLook), once the grove record (the day) is loaded and lit.
  today_save::begin();
  if (save::lifeFresh()) {
    for (int i = 0; i < speciesCount(); i++) today_save::clear(i);
    today_save::commit();
    Serial.println("[today] new lives -> every animal fresh");
  }
  for (int i = 0; i < speciesCount(); i++) today_save::log(i, "boot");
  // The herd (every-animal-alive D7): every hatched animal but the active one, from its saved block, and
  // only then attached to the save (a herd never loaded is never written over a block). After
  // restoreLife (a fresh life may switch the active animal to the panda), before lifeRefreshAll (it
  // sets every live slot's stage rate) and before the first flags (setNight's first call: the level).
  s_herd.setActive(activeSpeciesIndex());
  for (int i = 0; i < speciesCount(); i++)
    if (i != activeSpeciesIndex() && save::lifeRec(i).kind == (uint8_t)life::Kind::Hatched)
      s_herd.load(i, save::slotState(i), true);
  save::attachHerd(&s_herd);
  lifeRefreshAll("boot");              // also sets the stage need rate (applyNeedRate), before the catch-up
  play_save::begin();   // own NVS key "play": points, tricks, best catch per animal (play-and-games D8)
  // Grove (grove-and-rooms D13): own NVS key "grove". After syncTime (the day needs the clock) and
  // save::restore (the active animal). Every animal's line, then the active one is scored (a day that
  // ended while the device was off is credited here, once).
  grove_save::begin();
  {
    const uint16_t today = groveToday();
    for (int i = 0; i < speciesCount(); i++)
      if (i != activeSpeciesIndex()) grove_save::log(i, today, "boot");
  }
  groveScore("boot");
  Serial.printf("[play] tr: %s | %s\n", tr(TextId::PlayCaught), tr(TextId::TrickFlip));   // 1.4 check: Dutch by default
  Serial.printf("[life] active %s kind%u stage%u rate%u\n", activeSpecies().name,
                save::lifeRec(activeSpeciesIndex()).kind, save::lifeRec(activeSpeciesIndex()).stage,
                life::needRateQ8((life::Stage)save::lifeRec(activeSpeciesIndex()).stage));
  // Holiday mode (first-time-setup D14): saved in settings mode, applied once to every
  // hatched animal, before the catch-up (which then skips them: at grandma's). Persist the
  // animals first, then clear the flag, so a power cut can't lose the trip.
  // An egg has no use for it (hatch-and-grow): it stays as it is.
  if (settings::holidayPending()) {
    // Every hatched animal goes (every-animal-alive): the herd (already loaded and attached) and the
    // active pet when hatched; an egg stays as it is. Nothing hatched: no effect, the option still clears.
    int n = s_herd.sendAllAway();
    if (save::lifeRec(activeSpeciesIndex()).kind == (uint8_t)life::Kind::Hatched && pet.presence() != Presence::Grandma) {
      CareState c = pet.state();   // (one already at grandma's is left as it is and not counted, as in Herd::sendAllAway)
      c.away = true;
      pet.restore(c);
      n++;
    }
    if (n) save::writeNow(pet);   // nothing moved (all already away, or none hatched): nothing new to persist
    Serial.printf("[setup] holiday mode: %d animals went to grandma's\n", n);
    settings::setHolidayPending(false);
  }

  // Object tree, back to front: scene, pet, foreground, controls; picker on top.
  lv_obj_t* scr = lv_screen_active();
  theme::init();                        // shared styles + fonts, before any control is built
  grove_view::set(grove_save::rec(activeSpeciesIndex()).goodDays);   // kept until the scene builds them (D9)
  ui::buildScene(scr);
  logHeap("scene objects");
  // Everything that must not slide with the rooms lives on the overlay (grove-and-rooms D1), in
  // this order: pet, gift, foreground pool, ball, kite, the visitor's twin, effects, pet hit object, sponge + bath bar,
  // blanket + lamp, then the room tabs and dots on top.
  lv_obj_t* ov = ui::overlay();
  pet_view::begin(ov, s_arena, s_arena ? ARENA_BYTES : 0);   // rig objects after the scene
  pet_view::onSpeciesChanged();                          // place; attach the rig (parts into the arena)
  logHeap("rig attached");
  gift::setHeadAnchor(petHeadAnchor);
  gift::build(ov);                     // the worn gift: on the pet, behind every foreground effect (daydream, food, Z's, toys)
  anim::buildForeground(ov);
  s_ballImg = lv_image_create(ov);
  lv_image_set_pivot(s_ballImg, BALL_PX / 2, BALL_PX / 2);
  draw::show(s_ballImg, false);
  s_kite = draw::obj(ov, 0, 0, 14, 17, kiteDraw);
  draw::show(s_kite, false);
  visitor_view::buildFront(ov);        // the day's visitor's front twin (visitors-stay-and-play D4): in front of the pet, behind the hearts
  fx::seed(esp_random());
  fx::setHeadAnchor(headForFx);
  fx::build(ov);                       // particle pool + speech bubble, in front of the pet
  pethit::build(ov, onPetEdge);        // the pet touch layer: above the pet + effects, below every control (D1)
  grove_view::onTap(onGroveTap);       // the ball in the grass, visits, flower wiggles (D11)
  pethit::setBox(spriteX(), spriteY(), spriteW(), spriteH());
  anim::buildThoughtTap(ov, onWishTap);   // the wish bubble's touch target: above the pet hit object (D7)
  bath::build(ov);                     // sponge + progress bar + bubbles (hidden): above the pet hit object
  bedtime::build(ov, onLamp);          // blanket + lamp (hidden): beside the bath objects
  rooms::build(ov);                    // room backdrops (on their tiles), then the tabs + dots: top of the overlay
  rooms::onChange(onRoomChange);
  Serial.printf("[rooms] boot room %d, tileview scroll_x %d\n", rooms::current(), (int)lv_obj_get_scroll_x(ui::tileview()));
  logHeap("foreground objects");
  ui::buildControls(scr);
  hud::build(scr);                     // top bar: name, age, badge, heart meters
  hud::onMeterTap(onMeterTap);         // the meters' touch areas (y 0-33): shortcuts to their room (D7)
  refreshHudName();
  logHeap("controls");
  actionbar::reserveLeft(rooms::GROVE, STAR_STRIP_W);   // the Grove's star widget (story 6.4); animals gets the rest
  actionbar::build(scr, ACTIONS, sizeof(ACTIONS) / sizeof(ACTIONS[0]), onButton);
  logHeap("action bar");
  {   // the Grove's six-star bar in the reserved strip (grove-steady-care D6): one custom-draw object, shown with the page
    const Rect strip = actionbar::reservedRect(rooms::GROVE);
    s_starsObj = stars::build(scr, strip.x, strip.y, onStarTap);
    actionbar::setWidget(rooms::GROVE, s_starsObj);
  }
  logHeap("star widget");
  animalsFace();
  logHeap("animals face");
  catch_game::build(scr);              // the five falling items (hidden): under the game close control
  gameshell::build(scr, onGameClose);  // the game close control + placeholder title (hidden)
  egg::build(scr);                     // egg screen overlay (hidden): over the controls, under the banner
  lv_obj_add_event_cb(egg::overlay(), onEggPress, LV_EVENT_PRESSED, nullptr);
  egg::onBack(onEggBack);
  namepad::onSwitch(holdTouch);        // OK -> the question -> back: the same rule inside the keypad
  fx::buildBanner(scr);                // after the action bar: the banner draws over the buttons
  applyStatus();
  logHeap("objects built");

  touchBegin();
  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchRead);
  lv_timer_set_period(lv_indev_get_read_timer(indev), 10);   // ~100 Hz, like the old polling
  grownups::begin({openSettingsFromPet, settings::factoryReset, sleepFromBoot});   // BOOT button; 3 s erase hold = factory reset (D15); short press = dark (setup-deep-sleep D6)

  updateDayNight(true);   // starting phase (scene exists now) before the first paint
  // A boot inside the night is not a bedtime and not a care action: the pet is asleep at once (no
  // fresh wake window that would decay a need or show it awake; the quiet restart changes no need).
  if (pet.night()) { pet.sleepNow(); s_herd.sleepNow(); Serial.println("[care] boot at night: asleep at once"); }
  logHerd("boot");   // after the first night/school flags (a daytime boot clears last night's tucked/missed), before the catch-up
  runCatchUp(lastSeenAtBoot, "boot"); // after restore + the first night/school flags (D8); an active egg is skipped inside
  applyStatus();

  engine.start(millis());
  engine.forcePose(shownEmotion());
  s_wasHome = pet.presence() == Presence::Home;
  pet_view::setVisible(s_wasHome);
  syncEggScreen(millis());   // an egg: the egg screen replaces the pet; a hatched pet: its stage's proportions
  roomsSync();               // the tabs rest for an egg / away / school from the first frame (boot room: the Grove)
  scheduleNaming(millis(), NAME_AFTER_BOOT_MS);   // hatched but unnamed (a power cut mid-naming): ask again

  ui::setPoops(pet.poopCount());
  {
    const uint8_t v[4] = {pet.hunger(), pet.thirst(), pet.fun(), pet.hygiene()};
    hud::setNeeds(v, Pet::LOW_THRESHOLD);
  }
  lastStats[0] = pet.hunger(); lastStats[1] = pet.thirst();
  lastStats[2] = pet.fun();    lastStats[3] = pet.hygiene();
  lastPoop = pet.poopCount();
  lastTick = millis();
  s_lastInteract = lastTick;
  if (s_retryBoot && !s_timeSynced) {  // the retry failed again: the pet was untouched this long (the offline nap goes on)
    s_lastInteract = lastTick - s_retryUntouchedMs;
    if (s_retryUntouchedMs >= NAP_AFTER_MS) { pet.setNap(true); s_herd.setNap(true); logCare("offline nap (after the clock retry)"); }
  }
  s_idle.reset(lastTick);
  {   // each school day's own window, Mon..Sun, then the night
    static const char* const DAY[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    char line[200];
    size_t pos = 0;
    line[0] = 0;
    careLogAdd(line, sizeof(line), pos, "[care] school days=0x%02X", (unsigned)s_schedule.schoolDays);
    for (int k = 1; k <= 7; k++) {
      const int w = k % 7;                                           // Mon (1) .. Sat (6), then Sun (0)
      if (!(s_schedule.schoolDays & (1u << w))) continue;
      careLogAdd(line, sizeof(line), pos, " %s %02u:%02u-%02u:%02u", DAY[w],
                 (unsigned)(s_schedule.schoolStartMin[w] / 60), (unsigned)(s_schedule.schoolStartMin[w] % 60),
                 (unsigned)(s_schedule.schoolEndMin[w] / 60), (unsigned)(s_schedule.schoolEndMin[w] % 60));
    }
    careLogAdd(line, sizeof(line), pos, "  night %u-%u (min)", (unsigned)s_schedule.bedtimeMin, (unsigned)s_schedule.wakeMin);
    Serial.println(line);
  }
  {   // D11 accessors, as other features read them (the name is shown only by the candy font)
    uint8_t bm = 0, bd = 0;
    const bool bday = settings::birthday(bm, bd);
    Serial.printf("[setup] child name '%s', birthday %s %u/%u, language %s\n", settings::childName(),
                  bday ? "set" : "none", (unsigned)bd, (unsigned)bm, settings::language() == UI_LANG_EN ? "EN" : "NL");
  }
  logHeap("setup done");               // before the first frame: comparable with the earlier runs
  // D8: no frame, no backlight; the panel sleeps, the loop starts Dark. An empty boot (battery-awareness D6
  // step 5) starts the same way, with nothing open to close: a dark boot stays dark, a lit boot shows only the
  // charge-me screen from the loop's dark point (never the normal first frame).
  if (s_darkBoot != DarkBoot::None || s_battEmpty) {
    s_darkStop = DarkStop::None;
    s_chargeMeDue = s_battEmpty && s_darkBoot == DarkBoot::None;
    s_idle.startDark(lastTick);
    enterDark();                       // save, backlight 0, panel asleep: exactly the state after a normal enterDark
    logCare(s_darkBoot != DarkBoot::None ? "dark boot" : "empty boot");
    return;
  }
  // The first frame, then the backlight: the one place a boot lights the screen (D8).
  lv_refr_now(nullptr);
  backlight(BL_FULL);
  logHeap("first frame");
}

void loop() {
  powerDarkPoint();   // power-saving D5/D6: goes dark / light-sleeps / leaves dark; BEFORE `now` and the care tick
  const uint32_t now = millis();

  // Apply a latched species swap at exactly ONE point — the top of loop() (AD-13).
  // Render the "swapping..." beat first, so it is actually seen.
  if (s_pendingSwap >= 0) {
    const int idx = s_pendingSwap;
    s_pendingSwap = -1;
    lv_refr_now(nullptr);
    applySpeciesSwap(idx);
    hidePicker();
  }

#ifdef DEBUG_KEYS
  // Dev-only serial triggers (build with -DDEBUG_KEYS). The touch UI is the
  // shipping path; these just let a soak/verification run drive the device.
  while (Serial.available()) {
    const int c = Serial.read();
    const bool homeNow = pet.presence() == Presence::Home;
    if (c != 'Z' && c != 'i' && c != 'l') powerActivity();   // a debug key counts as activity, except Z and the read-only state dumps
    if (s_dbgBarKey) {                    // '#' + a digit: tap the page's n-th button (the digit is not its own key then)
      s_dbgBarKey = false;
      if (c >= '1' && c <= '6') { dbgBarTap(c - '0'); continue; }
    }
    if (c == '#') { s_dbgBarKey = true; continue; }
    static char s_script[160];            // '\\' ... '.': a scripted finger, "x y ms" steps with ';' between them, x -1 = no contact
    static int s_scriptN = -1;
    if (s_scriptN >= 0) {
      if (c != '.' && s_scriptN < (int)sizeof(s_script) - 1) { s_script[s_scriptN++] = (char)c; continue; }
      s_script[s_scriptN] = 0;
      s_scriptN = -1;
      fingerRun(s_script);
      continue;
    }
    if (c == '\\') { s_scriptN = 0; continue; }
    if (s_dbgShortKey) {                  // '*' + a digit: tap the thought bubble (0), a meter (1-4) or the name (5)
      s_dbgShortKey = false;
      if (c >= '0' && c <= '5') { dbgShortcutTap(c - '0'); continue; }
    }
    if (c == '*') { s_dbgShortKey = true; continue; }
    if (c == '`') { weather::debugNextHour(); s_lookAt = 0; continue; }
    if (c == '"') { display::dump(); continue; }   // a picture of the screen, over serial (tools/screen_png.py)
    if (c == '@') { dbgStarTap(); continue; }   // tap the Grove's star bar (one target)
    if (s_dbgGroveKey) {                  // '~' + a digit: tap the grove's ball / flower / pond / swing / treehouse / pet / visitor / puddle; 8 / 9 star debug
      s_dbgGroveKey = false;
      if (c >= '0' && c <= '9') { dbgGroveTap(c - '0'); continue; }
    }
    if (c == '~') { s_dbgGroveKey = true; continue; }
    if (c == 'Z') powerApply(s_idle.skip(millis()));          // next idle stage now (Awake > Dozing > Dimmed; Dark in group 4)
    else if (grownups::debugKey(c)) {}         // T virtual BOOT, Y open, C cancel
    else if (c == 'O') grownups::openSettingsConfirm();   // as after a 3 s gear hold
    else if (c == '=') battFakeStep();         // cycle a fake cell voltage (battery-awareness D7)
    else if (c == '0') frame_prof::toggle();   // frame profiler: where the refresh time goes (every 3 s)
    else if (c == '9') frame_prof::dump();     // the object tree, for mapping the profiler's #indices
    else if (c == '6') frame_prof::probe();    // calibration: extra invalidated areas every loop
    else if (c == '7' && life::partyPending(activeLife()) && !s_party.active && !fx::bannerBusy()) startParty(now);   // the growing-up party without a touch
    else if (c == '7' && milestoneDue() && !s_party.active && !fx::bannerBusy()) startMilestoneParty(now, milestoneDue());   // ... else a milestone party
    else if (c == '8' && namepad::isOpen()) {   // OK on the keypad, then yes to its question
      const bool asked = namepad::asking();
      Serial.printf("[life] DEBUG: %s '%s'\n", asked ? "yes to" : "OK on", namepad::text());
      namepad::accept();
    }
    else if (c == '_') {                  // a finger on the egg's back arrow (whether it shows or not)
      if (s_eggOn) fingerRun("26 26 150"); else Serial.println("[life] DEBUG: no egg screen");
    }
    else if (c == '?') fingerRun("30 13 3400");   // the 3 s hold on the pet's name
    else if (c == 'v' && homeNow && !s_eggOn && !pet.nightSleeping() && s_mode == Mode::Normal && !s_pickerOpen && !namepad::isOpen()) setMode(Mode::Catch);   // catch round; a synthetic finger sweeps it
    else if (c == 'j' && homeNow && !s_eggOn && !pet.nightSleeping() && s_mode == Mode::Normal && !s_pickerOpen && !namepad::isOpen()) { setMode(Mode::Memory); s_dbgMemSolve = true; }   // memory game, auto-solved
    else if (c == '1') { decor::setDate(0, 0); Serial.println("[prof] A/B: decor off (until reboot)"); }
    else if (c == '2') { static bool on = true; on = !on; ui::setScenery(on); Serial.printf("[prof] A/B: scenery %d\n", on); }
    else if (c == '3') { static bool on = true; on = !on; hud::setVisible(on); Serial.printf("[prof] A/B: hud %d\n", on); }
    else if (c == '4') { static bool on = true; on = !on; actionbar::setVisible(on); Serial.printf("[prof] A/B: actionbar %d\n", on); }
    else if (c == 'E') {                  // reset life to fresh: panda = egg, the others unstarted
      for (int i = 0; i < speciesCount(); i++)
        life::clear(save::lifeRec(i), i == findSpecies("panda") ? life::Kind::Egg : life::Kind::Unstarted);
      for (int i = 0; i < speciesCount(); i++) wardrobe_save::clear(i);   // a new life owns no piece yet
      wardrobe_save::commit();
      for (int i = 0; i < speciesCount(); i++) today_save::clear(i);      // nor a day's surprise
      today_save::commit();
      save::markLifeDirty();
      save::writeLifeNow();
      Serial.println("[life] DEBUG: reset to fresh (panda=egg); restarting");
      Serial.flush();
      esp_restart();
    }
    else if (c == 'W' && s_eggOn) { activeLife().warmth = 99; activeLife().tapPts = 0; s_eggSavedW = 99; Serial.println("[life] DEBUG: warmth 99"); }   // next step hatches
    else if (c == ';') {                  // synthetic egg presses: off -> fast (10/s) -> calm (1/s) -> off
      s_dbgEggTap = (uint8_t)((s_dbgEggTap + 1) % 3);
      s_dbgEggTapNext = now;
      Serial.printf("[life] DEBUG: egg auto-tap %s\n", s_dbgEggTap == 1 ? "fast (10/s)" : s_dbgEggTap == 2 ? "calm (1/s)" : "off");
    }
    else if (c == 'u' && s_eggOn) {       // +25 warmth (cracks at 33 / 66 / 90)
      life::LifeRec& r = activeLife();
      r.warmth = r.warmth > 75 ? 99 : (uint8_t)(r.warmth + 25);
      egg::wobble(now);
      Serial.printf("[life] DEBUG: warmth %u\n", r.warmth);
    }
    else if (c == 't') {                  // grant every trick and perform the next one (flip, dance, ...)
      static int nextTrick = 0;
      play_save::rec(activeSpeciesIndex()).tricks |= play::ALL_TRICKS;
      play_save::markDirty();
      Serial.printf("[play] DEBUG: trick %s\n", performTrick(now, nextTrick) ? "ok" : "refused");
      nextTrick = (nextTrick + 1) % play::TRICK_COUNT;
    }
    else if (c == 'Q') pet_view::hop(now);   // the tap hop alone (frame-time reference for the tricks)
    else if (c == 's' && !s_pickerOpen && !s_eggOn && !namepad::isOpen()) s_pendingSwap = (activeSpeciesIndex() + 1) % speciesCount();
    else if (c == '-' && !s_pickerOpen && !s_eggOn && !namepad::isOpen()) s_pendingSwap = (activeSpeciesIndex() + speciesCount() - 1) % speciesCount();   // previous species
    else if (c == 'P' && !s_pickerOpen && !s_eggOn && !namepad::isOpen()) openPicker();
    else if (c == 'B' && s_pickerOpen) closePicker();
    else if (c == '$' && s_pickerOpen) dbgPickerRow();   // the row's boxes, the hit search on the battery icon, a tap there
    else if (c == 'h') { logHeap("probe"); ui::sceneryStatus(); }
    else if (c == ']' || c == '[') rooms::go(rooms::current() + (c == ']' ? 1 : -1), true);   // one room (logs the change's frame times)
    else if (c == '>' || c == '<') { int x, y; rooms::debugTabCentre(c == '>', x, y); dbgTap(x, y); }   // tap a tab
    else if (c == '|') {                  // tap-through probe: a clickable object on the Grove tile, under the overlay
      static bool on = false;
      on = !on;
      int x, y;
      lv_obj_t* probe = rooms::debugProbe(on, x, y);
      if (on) {
        lv_obj_update_layout(lv_screen_active());
        lv_point_t pt = {(int32_t)x, (int32_t)y};
        lv_obj_t* hit = lv_indev_search_obj(lv_screen_active(), &pt);
        lv_obj_t* par = hit ? lv_obj_get_parent(hit) : nullptr;
        Serial.printf("[rooms] hit search at %d,%d: %s (parent: %s); overlay clickable %d\n", x, y,
                      hit == probe ? "the probe" : hit ? "another object" : "nothing",
                      par == ui::groveTile() ? "the Grove tile" : par == ui::overlay() ? "the overlay" : "other",
                      (int)lv_obj_has_flag(ui::overlay(), LV_OBJ_FLAG_CLICKABLE));
        dbgTap(x, y);
      }
    }
    else if (c == 'G') { save::writeNow(pet); setupmode::restartInto(setupmode::Intent::Settings); }
    else if (c == 'U') { save::writeNow(pet); setupmode::restartInto(setupmode::Intent::FirstTime); }
    else if (c == '!') { Serial.println("[power] DEBUG: abort (a crash at night must boot dark)"); Serial.flush(); abort(); }
    else if (c == 'X') { save::writeNow(pet); settings::forget(); Serial.flush(); esp_restart(); }   // dev: drop the settings (re-seed)
    else if (c == 'L' && !s_pickerOpen) {   // toggle NL/EN and relabel (picker re-reads tr() on open)
      setLanguage(language() == Lang::NL ? Lang::EN : Lang::NL);
      ui::relabel();
      lv_obj_update_layout(lv_screen_active());
      Serial.printf("[lang] %s:", language() == Lang::NL ? "NL" : "EN");
      Serial.printf(" %s / %s\n", tr(TextId::CtxHome), tr(TextId::PickChoose));
    }
    else if (!s_pickerOpen) {
      if      (c == 'F') {                    // +1 h of world time for every animal (one step, as before)
        pet.update(3600000);
        if (s_herd.update(3600000)) save::markDirty();
        logCare("+1h");
        logHerd("+1h");
      }
      else if (c == 'I') logHerd("state");    // every hatched animal, the active one from `pet`
      else if (c == 'i') {
        logCare("state");
        const time_t t = time(nullptr);
        struct tm lt;
        localtime_r(&t, &lt);
        Serial.printf("[daynight] clock %s, %02d:%02d:%02d local, last sync %lld, last check %lld\n",
                      s_timeSynced ? "known" : "unknown", lt.tm_hour, lt.tm_min, lt.tm_sec,
                      (long long)s_lastSyncUtc, (long long)s_lastCheckUtc);
        grove_save::log(activeSpeciesIndex(), groveToday(), "state");
        Serial.printf("[grove] powered-on %lu min, bar stars %u\n", (unsigned long)grove_save::poweredOnMin(), (unsigned)stars::shown());
        { const play_save::Rec& pr = play_save::rec(activeSpeciesIndex());
          Serial.printf("[play] %s pts=%u books=%u tricks=0x%02X\n", activeSpecies().name, (unsigned)pr.points, (unsigned)pr.books, (unsigned)pr.tricks); }
      }
      else if (c == 'H') callPetHome();       // as BTN_HOME
      else if (c == 'A') {                    // off to grandma's now (as after a day sick); 'H' calls home
        CareState st = pet.state();
        st.sick = true;
        st.away = true;
        pet.restore(st);
        logCare("to grandma's");
      }
      else if (c == 'R') {                    // a BOOK read that counts, gap ignored; its end runs as normal (books D11)
        const bool ok = homeNow && !s_eggOn && s_mode == Mode::Normal && !namepad::isOpen() &&
                        activeLife().kind == (uint8_t)life::Kind::Hatched;
        if (ok) startRead(true);
        Serial.printf("[play] DEBUG: counted read %s\n", ok ? (s_read.ignoreGap ? "started" : "joins a pending read") : "refused");
      }
      else if (c == 'm') { pet.medicine(); logCare("medicine"); }
      else if (c == 'x' && homeNow) { if (!refused(Refuse::Snack) && pet.snack()) { startEat(now, (int)Consume::Snack); logCare("snack"); } }
      else if (c == 'D') { s_dbgNight = 0; setNightAll(false); logCare("forced day"); logHerd("forced day"); }
      else if (c == 'N') { s_dbgNight = 1; setNightAll(true);  logCare("forced night"); logHerd("forced night"); }
      else if (c == 'K') runCatchUp((int64_t)time(nullptr) - 8 * 3600, "K (8 h)");
      else if (c == 'b') { const bool first = !pet.tucked(); pet.tuckIn(); if (pet.tucked()) { lightsOut(); careStar(grove::CARE_TUCK, 0, first); } logCare("tuck-in"); }
      else if (c == 'M') {                    // 6.1: school/night at 10:00 instead of the real minute (toggle)
        s_dbgMin = s_dbgMin < 0 ? 10 * 60 : -1;
        updateDayNight(false);
        logCare(s_dbgMin < 0 ? "clock: real minute" : "clock: 10:00");
      }
      else if (c == 'V' && s_timeSynced) {    // 6.1: school holiday (RAM only) covering today -> ended yesterday -> none
        static int step = 0;
        step = (step + 1) % 3;
        const time_t t = time(nullptr), y = t - 86400;
        struct tm a, b; localtime_r(&t, &a); localtime_r(&y, &b);
        const uint32_t today = (uint32_t)(a.tm_year + 1900) * 10000 + (a.tm_mon + 1) * 100 + a.tm_mday;
        const uint32_t yday = (uint32_t)(b.tm_year + 1900) * 10000 + (b.tm_mon + 1) * 100 + b.tm_mday;
        s_schedule.breaks[0] = step == 1 ? care::DateRange{yday, today} : step == 2 ? care::DateRange{yday, yday}
                                                                                  : care::DateRange{0, 0};
        updateDayNight(false);
        Serial.printf("[holiday] break %lu..%lu (%s)\n", (unsigned long)s_schedule.breaks[0].from,
                      (unsigned long)s_schedule.breaks[0].to, step == 1 ? "covers today" : step == 2 ? "ended yesterday" : "none");
        logCare("holiday test");
      }
      else if (c == 'S') {                    // toggle forced school (weekday school time)
        s_dbgSchool = s_dbgSchool == 1 ? 0 : 1;
        feedSchool(s_timeSynced, 0, 0, 0);    // pet and every off-screen animal (each with its own hatch-day exemption)
        logCare(s_dbgSchool == 1 ? "forced school" : "forced no school");
        logHerd(s_dbgSchool == 1 ? "forced school" : "forced no school");
      }
      else if (c == 'f' && homeNow) { const uint8_t h0 = pet.hunger(); if (!refused(Refuse::Meal) && pet.meal()) { startEat(now, (int)Consume::Food); rewardFor(Reward::Feed); logCare("meal (f)"); careStar(grove::CARE_MEAL, h0); } }
      else if (c == 'd' && homeNow) { const uint8_t t0 = pet.thirst(); if (!refused(Refuse::Drink) && pet.drink()) { startEat(now, (int)Consume::Water); rewardFor(Reward::Drink); careStar(grove::CARE_DRINK, t0); } }
      else if (c == 'p' && homeNow) { careStar(grove::CARE_PLAY, pet.fun()); pet.play();  startPlay(now); rewardFor(Reward::Play); }
      else if (c == 'k' && homeNow && playKindSupported(PLAY_KICK)) startPlay(now, PLAY_KICK);   // the kick alone (story 8 gives it the grove's ball)
      else if (c == 'c' && homeNow) setMode(s_mode == Mode::Bath ? Mode::Normal : Mode::Bath);   // the bath (was the instant clean)
      else if (c == '%') {                    // a synthetic scrub for 4 s: completes a running bath through bath::tick
        s_dbgScrubUntil = s_mode == Mode::Bath ? now + 4000 : 0;
        Serial.printf("[play] DEBUG: scrub %s\n", s_dbgScrubUntil ? "4 s" : "ignored (no bath)");
      }
      else if (c == '5') { s_dbgBootIsTouch = true; Serial.println("[power] DEBUG: the next BOOT wake from dark counts as a waking tap"); }
      else if (c == '^') {                    // hide / show the grove's unlocks (a same-animal frame-time A/B)
        static bool shownU = true;
        shownU = !shownU;
        grove_view::setScenery(shownU && s_mode != Mode::Catch);
        Serial.printf("[grove] DEBUG: unlocks %s\n", shownU ? "shown" : "hidden");
      }
      else if (c == '&') {                    // +1 grove day for good (stars, good-care day and "today" roll over; 'g' is the life day)
        groveToday();                         // the clock's last day current first
        const uint16_t d = grove_save::debugNextDay();
        Serial.printf("[grove] DEBUG: +1 grove day -> day %u\n", (unsigned)d);
        groveScore("day");
        todayLook(now, true);
      }
      else if (c == '(') {                    // today's idea: the next allowed one, not done (fresh-days-and-wardrobe 6.4)
        const int slot = activeSpeciesIndex();
        todayLook(now, true);                 // the open day fixed first (an egg or unnamed pet: no surprise)
        today::TodayRec& r = today_save::rec(slot);
        const uint8_t allowed = ideasAllowed(slot);
        if (!r.scene || !allowed) { Serial.println("[today] DEBUG: no idea to set (no open day or no idea allowed)"); }
        else {
          uint8_t i = r.idea;
          do { i = (uint8_t)(i % today::IDEA_MAX + 1); } while (!(allowed & today::ideaBit((today::Idea)i)));
          r.idea = i;
          r.flags &= (uint8_t)~today::FLAG_DONE;
          today_save::commit();
          Serial.printf("[today] DEBUG: idea -> %s (not done)\n", today::ideaName(i));
          today_save::log(slot, "debug idea");
        }
      }
      else if (c == '{') {                    // today's scene: the next kind (six visitors, wet, wind), the visitor not met (7.2)
        const int slot = activeSpeciesIndex();
        todayLook(now, true);                 // the open day fixed first (an egg or unnamed pet: no surprise)
        if (slot < 0 || slot >= CARE_SLOTS || !today_save::rec(slot).scene) { Serial.println("[today] DEBUG: no scene to set (no open day)"); }
        else {
          today::TodayRec& r = today_save::rec(slot);
          r.scene = (uint8_t)(r.scene % today::SCENE_MAX + 1);
          r.flags &= (uint8_t)~today::FLAG_MET;
          today_save::commit();
          s_meet = Meeting();
          s_visBye = VisitorBye();                  // it has not said goodbye today (the new kind's day)
          visitor_view::want(today::Scene::None);   // a fresh start, even for the kind it had
          const today::Scene k = (today::Scene)r.scene;
          Serial.printf("[today] DEBUG: scene -> %s (not met)%s\n", today::sceneName(r.scene),
                        today::isVisitor(k) && !(biomeVisitors() & today::visitorBit(k)) ? " (not one of this world's visitors)" : "");
          today_save::log(slot, "debug scene");
        }
      }
      else if (c == '/') {                    // the visitor's goodbye now, as at the night window (visitors-stay-and-play D5)
        const int slot = activeSpeciesIndex();
        const today::Scene k = visitorDue();
        if (k == today::Scene::None || !visitorBye(now, slot, k, today_save::rec(slot).day, "debug"))
          Serial.printf("[today] DEBUG: no visitor to say goodbye (%s)\n", k == today::Scene::None ? "none due today (or it already said goodbye)" : "it is not on screen in the Grove, or already leaving");
      }
      else if (c == ')') {                    // the active animal's ideas come true -> 6 (the next one brings the sun hat); again -> 14 (it has the beanie too)
        life::WardrobeRec& w = activeWardrobe();
        w.ideasDone = w.ideasDone == 6 ? 14 : 6;
        wardrobe_save::commit();
        Serial.printf("[today] DEBUG: ideasDone -> %u\n", (unsigned)w.ideasDone);
        wardrobe_save::log(activeSpeciesIndex(), activeLife().gifts, "debug ideas");
      }
      else if (c == '}') {                    // the next other style's count -> one short of its need (D10)
        static uint8_t s_dbgPracticeStyle = 3;  // the last style set, 0..3 (sparkly, sporty, sleepyhead, foodie): the first press tries sparkly
        const int slot = activeSpeciesIndex();
        const life::LifeRec& lr = activeLife();
        if (slot < 0 || slot >= CARE_SLOTS || lr.kind != (uint8_t)life::Kind::Hatched || lr.stage != (uint8_t)life::Stage::Grown ||
            lr.style < (uint8_t)life::Style::Sparkly || lr.style > (uint8_t)life::Style::Foodie) {
          Serial.println("[wardrobe] DEBUG: practice needs a grown-up");
        } else {
          life::WardrobeRec& w = activeWardrobe();
          int pick = -1;
          for (int n = 1; n <= 4 && pick < 0; n++) {   // the next style after the last one: not its own, not earned
            const int i = (s_dbgPracticeStyle + n) % 4;
            if (i != lr.style - 1 && !(w.styleGifts & (1u << i))) pick = i;
          }
          if (pick < 0) {
            Serial.println("[wardrobe] DEBUG: every other style's accessory is earned");
          } else {
            s_dbgPracticeStyle = (uint8_t)pick;
            w.styleCount[pick] = (uint8_t)(life::practiceNeed((life::Style)(pick + 1)) - 1);
            s_careCap[slot].started[pick] = false;   // a fresh hour for that kind, so the next care counts
            wardrobe_save::commit();
            static const char* const KIND[4] = {"a bath (dirty)", "play", "a book or a tuck-in", "a snack"};
            Serial.printf("[wardrobe] DEBUG: practice %u -> %u, one short: %s brings the present\n", (unsigned)pick,
                          (unsigned)w.styleCount[pick], KIND[pick]);
            wardrobe_save::log(slot, lr.gifts, "debug practice");
          }
        }
      }
      else if (c == '+') {                    // +1 good-care day for the active animal, reveal pending (story 7's unlocks)
        grove::GroveState& g = grove_save::rec(activeSpeciesIndex());
        if (g.goodDays < grove::DAY_MAX) g.goodDays++;
        g.pendingReveal = 1;
        grove_save::writeNow();
        grove_save::log(activeSpeciesIndex(), groveToday(), "DEBUG +1 good day");
      }
      else if (c == 'q') fx::burst(fx::Particle::Heart, 160, 120, 4);   // 'b' is tuck-in: bursts live on 'q'
      else if (c == 'y') fx::say(&icon_drop, tr(TextId::MsgNapped));   // picture + wrapped text path
      else if (c == 'J' && s_timeSynced) {    // candy D9: cycle a date override (10 Jan, 5 Feb, 10 Apr, 4 Jul, 30 Oct, 24 Dec, 1 Jan, the birthday)
        s_dbgDate = s_dbgDate >= (int)(sizeof(DBG_DATES) / sizeof(DBG_DATES[0])) ? -1 : s_dbgDate + 1;
        decor::rearm();
        updateDayNight(false);
      }
      else if (c == 'n') {                                            // four at once: three show, the fourth is dropped
        fx::banner("Fijne verjaardag, Annelotte!", fx::Burst::Hearts);
        fx::banner("Eerste", fx::Burst::Stars);
        fx::banner("Tweede", fx::Burst::Sparks);
        fx::banner("Derde (dropped)");
      }
      else if (c == 'e') {                    // cycle a forced emotion (the rig's expressions)
        s_dbgEmotion = s_dbgEmotion >= (int)Emotion::Grumpy ? -1 : s_dbgEmotion + 1;
        Serial.printf("[rig] emotion override: %s\n", s_dbgEmotion < 0 ? "off" : EMO_NAME[s_dbgEmotion]);
      }
      else if (c == 'a') {                    // toggle "away": the pet is not drawn
        s_dbgAway = !s_dbgAway;
        pet_view::setVisible(!s_dbgAway && pet.presence() == Presence::Home);
        Serial.printf("[rig] debug away %s (visible=%d)\n", s_dbgAway ? "on" : "off", pet_view::visible());
      }
      else if (c == 'z') { s_bubble.next = now - (DREAM_GAP_MS - WISH_GAP_MS); }   // the next bubble (a daydream too) now
      else if (c == 'l') {                                 // life counters + style
        const life::LifeRec& r = activeLife();
        Serial.printf("[life] counters sparkly %u sporty %u sleepy %u foodie %u | style %u flourish %u gifts %u stage %u rate %u nap %d\n",
                      r.counters[0], r.counters[1], r.counters[2], r.counters[3], r.style,
                      (unsigned)life::flourishStyle(r), r.gifts, r.stage, (unsigned)pet.stageRateQ8(),
                      (int)pet.stageNapping());
        wardrobe_save::log(activeSpeciesIndex(), r.gifts, "l");
      }
      else if (c == 'r') {                                 // cycle a forced style flourish: off, sparkly, sporty, sleepyhead, foodie
        s_dbgStyle = s_dbgStyle >= 3 ? -1 : s_dbgStyle + 1;
        s_nextFlourish = s_dbgStyle >= 0 ? now + 3000 : 0;
        Serial.printf("[life] DEBUG: flourish style override %d\n", s_dbgStyle);
      }
      else if (c == 'g') {                                 // +1 life day (works with and without a clock)
        life::LifeRec& r = activeLife();
        if (r.kind == (uint8_t)life::Kind::Hatched) {
          r.awakeMin = r.awakeMin > 0xFFFF - 1440 ? 0xFFFF : (uint16_t)(r.awakeMin + 1440);
          if (r.hatchEpoch > 86400) r.hatchEpoch -= 86400;
          save::markLifeDirty();
          lifeRefreshAll("g");
          updateAgeSlot();
          Serial.printf("[life] DEBUG: +1 day -> day %lu stage %u celebrated %u\n",
                        (unsigned long)life::currentDay(r, lifeUtc(), lifeTz()), r.stage, r.celebrated);
        }
      }
      else if (c == 'w') pet_view::sweep(now, 10000);      // synthetic finger for 10 s (frame-time runs)
      else if (c == 'Y') pet_view::toggleBaby(now);        // baby <-> grown-up proportions, RAM only (frame-time runs)
      else if (c == 'o') { pet.load(pet.hunger(), pet.thirst(), pet.fun(), pet.hygiene(), Pet::MAX_POOP); }
    }
  }
#endif

  // INVARIANT (power-saving D7): charge the elapsed time FIRST, under the night/school flags that held
  // for all of it, THEN refresh the flags (updateDayNight / refreshCareFlags below). After a dark sleep
  // this one line charges the whole gap; never move a flag refresh above it.
  chargeCare(now);
  ui::setPhase(now);   // breeze phase for grass/clouds/birds/critters

#if DAYNIGHT_DEMO
  static uint32_t nextDemo = 0; static int demoMin = 5 * 60;
  if ((int32_t)(now - nextDemo) >= 0) {
    nextDemo = now + DAYNIGHT_DEMO_MS;
    demoMin = (demoMin + 15) % 1440;
    const int R = 6 * 60 + 33, S = 20 * 60 + 37;
    int cx, cy;
    if (sunPos(demoMin, R, S, cx, cy)) setSun(cx, cy); else setMoon(moon::phase(time(nullptr)));
    const SkyPhase p = skyPhaseFor(demoMin, R, S);
    if (p != s_dayPhase) {
      Serial.printf("[daynight] DEMO %02d:%02d phase=%s\n", demoMin / 60, demoMin % 60, PHASE_NAME[p]);
      s_dayPhase = p;
      setSkyPhase(p);
    }
  }
#else
  static uint32_t nextDayNight = 0;
  // Throttled to once a minute, except on a dark wake pass: an edge may come < 60 s after the last wake.
  if (s_wakePass || (int32_t)(now - nextDayNight) >= 0) {   // wrap-safe (millis() wraps after 49.7 days)
    nextDayNight = now + 60000;
    if (refreshCareFlags()) lightForEdge(now);
    timeCheckPoll();
  }
#endif
  // Morning appetite (need-pacing D3): a night -> day edge latched by setNight() this pass (the flag
  // refresh above, powerDarkPoint's pre-dark refresh, a dark timer wake's pass, or the D/N keys).
  // After chargeCare + the refresh, so the night was charged as night. Taken EVERY pass, before any
  // early return, so a latch from an egg / modal pass never fires later.
  if (pet.takeWake()) {
    if (activeLife().kind == (uint8_t)life::Kind::Hatched) {
      pet.morningAppetite();
      save::markDirty();
      logCare("morning appetite");
    }
    groveScore("wake");               // the wake transition scores the night's open day (grove-and-rooms D12)
  }
  roomsSync();   // the rooms (D2, D8): after the care tick + flags, above every early return below
  // Life minutes: every whole minute elapsed (a dark gap too), and a stage/age refresh on each dark wake pass.
  static uint32_t nextLifeMin = 60000;
  if (s_wakePass || (int32_t)(now - nextLifeMin) >= 0) {
    uint32_t mins = 0;
    if ((int32_t)(now - nextLifeMin) >= 0) {
      mins = 1 + (now - nextLifeMin) / 60000;
      nextLifeMin += mins * 60000;
    }
    grove_save::addMinutes(mins);   // the grove's no-clock counter: real minutes (before LIFE_DEMO scales them)
    if (groveToday() != s_groveDay) groveScore("day");   // a new grove day (also without a clock: no wake edge then)
    lifeMinuteTick(mins);
  }
  s_wakePass = false;
  if (!s_dark && s_idle.stage() != power::Stage::Dark) todayLook(now, false);   // the day's surprise: roll over and fix at the first lit look

  // The battery while lit (D2); a dark wake already read it at the top of this pass.
  if (!s_dark && (int32_t)(now - s_battNextAt) >= 0) readBattery();
  // The red blink (D5), after the flags refresh. Dark (a silent wake: Blink or any other timer, an unconfirmed
  // lap; or the pass before enterDark): the whole pulse now, the panel is asleep or about to be. Lit: the
  // non-blocking pulse. A dark wake that lights skips it (the lit passes after leaveDark blink).
  if (s_idle.stage() == power::Stage::Dark) battBlinkTick(now, true);
  else if (!s_dark) battBlinkTick(now, false);

  // Heap trace once a minute (soak evidence).
  static uint32_t nextHeap = 60000;
  if ((int32_t)(now - nextHeap) >= 0) {
    nextHeap = now + 60000;
    logHeap("minute");
    // Keep the bubble deadline within a minute of now while it waits (away, asleep, busy), so the
    // wrap-safe compare below never meets a deadline more than 24.8 days old (it would read as future).
    if ((int32_t)(now - s_bubble.next) > 60000) s_bubble.next = now - 60000;
  }

  // Grown-ups (D13): the BOOT button on every screen (also while the picker is
  // open or the pet is away), and the picker gear's 3 s hold. The settings confirm
  // and the erase screen are modal: the pet waits under them, like the picker.
  grownups::poll(now, s_touchDown);
  if (grownups::buttonDown()) powerActivity();   // a BOOT press is activity
  powerStep();                                    // the idle chain runs before the modal early returns (D9)
  if (s_pickerOpen && s_gearAt) {
    if (s_gearUpAt) {
      if (now - s_gearUpAt > HOLD_GRACE_MS) {   // let go for good before 3 s: a tap, say how it works
        Serial.printf("[boot] gear tap (%u ms)\n", (unsigned)(s_gearUpAt - s_gearAt));
        s_gearAt = 0;
        s_gearUpAt = 0;
        lv_label_set_text(s_pkTitle, tr(TextId::PickGearHint));
        s_gearHintUntil = now + GEAR_HINT_MS;
        if (!s_gearHintUntil) s_gearHintUntil = 1;
      }
    } else if (now - s_gearAt >= GEAR_HOLD_MS) {
      s_gearAt = 0;
      Serial.println("[boot] gear held 3 s");
      grownups::openSettingsConfirm();
    }
  }
  if (s_pickerOpen && s_gearHintUntil && (int32_t)(now - s_gearHintUntil) >= 0) {
    s_gearHintUntil = 0;
    lv_label_set_text(s_pkTitle, tr(TextId::PickChoose));
  }
  static bool s_grownupsUp = false;  // their question or erase screen opened or closed: that touch is done (safer-choices D3)
  if (grownups::modal() != s_grownupsUp) { s_grownupsUp = !s_grownupsUp; holdTouch(); }
  if (grownups::modal()) {
    s_renameHold = tap::HoldTracker();   // (a hold on the name that a BOOT press interrupted starts over)
    hud::setNameHeld(false);
    s_bubble.active = false;        // (paused: the gap still runs from its open, so it does not pop back on close)
    lvglPass();
    delay(s_loopDelay);
    return;
  }

  // The naming keypad (D12): opens when it is due and nothing else is up (no picker, egg, mode or party;
  // s_nameAt stays pending until then); it is modal, like the picker.
  if (s_nameAt && !namepad::isOpen() && !s_pickerOpen && !s_eggOn && s_mode == Mode::Normal && !s_party.active &&
      (int32_t)(now - s_nameAt) >= 0) openNaming();

  renameTick(now);   // the 3 s hold on the name (safer-choices D7)

  static bool s_fxPaused = false;   // the picker / keypad cover the scene: hold the banner / bubble timelines
  const bool modalUp = s_pickerOpen || namepad::isOpen();
  if (modalUp != s_fxPaused) { s_fxPaused = modalUp; fx::pause(s_fxPaused, now); }
  if (modalUp) {                    // modal: the scene is frozen + hidden while the picker / keypad is up
    if (s_pickerOpen && s_read.pending && pet.emotion() != Emotion::Reading) {
      s_read = PendingRead();       // the reading ended under the picker: it doesn't count (books D3)
      Serial.println("[play] read ended under the picker: no book");
    }
    s_bubble.active = false;        // (paused: the gap still runs from its open, so it does not pop back on close)
    lvglPass();
    delay(s_loopDelay);
    return;
  }

  ui::animateScenery();   // move movers / sway grass; LVGL redraws only what changed

  // The egg screen: it replaces the pet, the controls and the meters (hatch-and-grow D6).
  if (s_eggOn) {
#ifdef DEBUG_KEYS
    if (s_dbgEggTap && (int32_t)(now - s_dbgEggTapNext) >= 0) {   // ';': a synthetic press through the egg's handler
      onEggPress(nullptr);
      s_dbgEggTapNext = now + (s_dbgEggTap == 1 ? 100 : 1000);
    }
#endif
    eggTick(now);
    visitor_view::want(today::Scene::None);   // an egg has no surprise (a swap from a visitor day to an egg)
    weatherOff();
    if (s_eggOn) {                      // (hatching leaves the egg screen this frame; the rest of loop runs next time)
      save::tick(now, pet);
      grove_save::tick(now);
      decor::tick(now, !s_dimmed && !s_dark);
      fx::tick(now);
      lvglPass();
      delay(s_loopDelay);
      return;
    }
  }

  // Pet ownership: eat expiry, emotion changes, ambient animations. Exactly one
  // pose writer per frame (kick > visit > tic > emotion).
  const bool home = pet.presence() == Presence::Home;
  visitTick(now, home);   // a grove visit: over, cut short, or the eyes on the unlock (D11)
  if (home != s_wasHome) {              // left for / came back from school / grandma's
    s_wasHome = home;
    bool show = home;
#ifdef DEBUG_KEYS
    show = show && !s_dbgAway;
#endif
    pet_view::setVisible(show);         // away = the rig is not drawn
    if (!home) {                        // stop every foreground animation
      fx::clear();
      eat.active = play_.active = cln.active = s_bubble.active = false;
      play_.nbx = play_.nby = -999;
      s_kickPose = -1;
      if (slp.active) stopSleep();
    } else {
      updateGiraffe(shownEmotion());
      engine.enterIdle(now);
    }
  }
  if (!home) {
    // hidden: nothing to animate
  } else if (eat.active) {
    if (now - eat.start >= EAT_TOTAL) {
      eat.active = false;
      updateGiraffe(shownEmotion());
    }
  } else if (play_.active && play_.kind == PLAY_KICK) {
    tickKick(now);
  } else if (pet_view::visiting()) {
    // a grove visit owns the pet (kick > visit > tic > emotion): no tic, no emotion write until visitTick ends it
  } else {
    const Emotion e = shownEmotion();
    if (e != engine.emotion()) {
      if (slp.active) stopSleep();
      updateGiraffe(e);
      if (e == Emotion::Happy) engine.enterIdle(now);
    }
    engine.tickIdle(now);

    if (e == Emotion::Sleepy) {
      if (!slp.active) startSleep(now);
    } else if (slp.active) {
      stopSleep();
    }

    if (play_.active) tickPlay(now);
  }
  if (cln.active) tickClean(now);
  const void* thought = bubbleTick(now);

  // Foreground effects: position / show / hide from this frame's state.
  const bool playing = play_.active;
  anim::showEat(eat.active, now - eat.start, (Consume)eat.kind);
  anim::showSleepZ(slp.active, now - slp.start);
  // A wish and today's idea are tappable (D7, fresh-days-and-wardrobe D5), but not the cuddle idea (it has no room: a
  // press reaches the pet); the plug and a daydream have what == None and no idea, so a press falls through to the pet.
  const bool thoughtTap = s_bubble.what != Wish::None || (s_bubble.idea && s_bubble.idea != (uint8_t)today::Idea::Cuddle);
  anim::showThought(s_bubble.active && !fx::speaking(), thought, thoughtTap,
                    s_bubble.morning || (s_bubble.weather && thought) ? anim::dreamMark() : s_bubble.idea ? anim::ideaMark() : nullptr,
                    thoughtPiece(s_bubble.weather));
  anim::showButterfly(playing && play_.kind == PLAY_BUTTERFLY, now - play_.start, PLAY_MS[PLAY_BUTTERFLY]);
  anim::showBubbles(playing && play_.kind == PLAY_BUBBLES, now - play_.start);
  showKite(playing && play_.kind == PLAY_KITE, now - play_.start);
  showBall(playing && play_.kind == PLAY_KICK);

  // Meters + poop: update the widgets the instant a value changes.
  const uint8_t hu = pet.hunger(), th = pet.thirst(), fn = pet.fun(), hy = pet.hygiene();
  if (hu != lastStats[0] || th != lastStats[1] || fn != lastStats[2] || hy != lastStats[3]) {
    const uint8_t v[4] = {hu, th, fn, hy};
    hud::setNeeds(v, Pet::LOW_THRESHOLD);
    lastStats[0] = hu; lastStats[1] = th; lastStats[2] = fn; lastStats[3] = hy;
    save::markDirty();
  }
  const uint8_t pc = pet.poopCount();
  if (pc != lastPoop) {
    ui::setPoops(pc);
    lastPoop = pc;
    save::markDirty();
  }

  applyStatus();

  // Care button rests (need-pacing D4/D5, every-animal-alive D8): the ring follows the SHOWN animal's rest in
  // REST_STEPS coarse steps (actionbar touches LVGL only on a step change; it caches the step it drew, so a
  // swap shows the new animal's ring on the first pass). Every slot's expired rest is forgotten, not just
  // the shown one's: an off-screen rest must not wrap back into "resting" after ~49.7 days.
  for (int i = 0; i < CARE_SLOTS; i++) { s_feedRest[i].clearIfReady(now); s_drinkRest[i].clearIfReady(now); }
  clearOldBookStamps(now);   // the same for the counted-book gap stamps
  const Rest* feedRest = restFor(ui::BTN_FEED);
  const Rest* drinkRest = restFor(ui::BTN_DRINK);
  actionbar::setRest(ui::BTN_FEED, feedRest ? feedRest->progress(now, actionbar::REST_STEPS) : actionbar::REST_STEPS);
  actionbar::setRest(ui::BTN_DRINK, drinkRest ? drinkRest->progress(now, actionbar::REST_STEPS) : actionbar::REST_STEPS);

  // The sponge bath (D3): leaving home or the egg screen ends it; a full scrub applies the one core clean.
  if (s_mode == Mode::Bath) {
    if (!home || s_eggOn) {
      setMode(Mode::Normal);
    } else {
      bool scrubDown = s_touchDown;
      int scrubX = s_tx, scrubY = s_ty;
#ifdef DEBUG_KEYS
      if (s_dbgScrubUntil && (int32_t)(now - s_dbgScrubUntil) < 0) {   // '%': a synthetic scrub across the pet
        const Rect pb = stagePetBox();
        scrubDown = true;
        scrubX = pb.x + pb.w / 2 + (int)(36.0f * sinf((float)now / 70.0f));
        scrubY = pb.y + pb.h / 2;
      } else {
        s_dbgScrubUntil = 0;
      }
#endif
      const bath::Result br = bath::tick(now, scrubDown, scrubX, scrubY);
      if (br == bath::Result::Complete) {
        careStar(grove::CARE_BATH, pet.hygiene());    // a completed bath, Hygiene before pet.clean(): before the bursts below take the pool
        const uint8_t n = pet.poopCount();
        const bool wasDirty = n > 0 || pet.hygiene() < 100;
        pet.clean(); startClean(now, n); rewardFor(Reward::Clean, n);
        if (wasDirty) careNote(life::CareKind::Clean);
        const SpeciesAnchors a = pet_view::anchors();
        fx::burst(fx::Particle::Heart, a.mouthX, a.mouthY - 6, 3, 40);
        fx::say(&icon_soap, tr(TextId::PlaySqueaky));
        Serial.printf("[play] bath complete (poops %u)\n", (unsigned)n);
        setMode(Mode::Normal);
        todayNote(today::CareEvent::BathFinished);   // a finished bath (D5): the reaction waits for the clean-up
      } else if (br == bath::Result::Idle) {
        Serial.println("[play] bath idle timeout");
        setMode(Mode::Normal);
      }
    }
  }
  // Bedtime / the game shell: leaving home or the egg screen ends them; idle timeouts too.
  if (s_mode == Mode::Bedtime || inGameMode()) {
    if (s_touchDown) s_modeIdleAt = now;
    const uint32_t idleMax = s_mode == Mode::Bedtime ? play_tune::BED_IDLE_MS : play_tune::GAME_IDLE_MS;
    if (!home || s_eggOn || (int32_t)(now - s_modeIdleAt) >= (int32_t)idleMax ||   // wrap-safe: a mode entered mid-pass stamps after `now`
        (s_mode == Mode::Bedtime && (!pet.night() || (pet.tucked() && pet.nightSleeping())))) {
      Serial.printf("[play] mode %u ended (idle / left home / night over)\n", (unsigned)s_mode);
      setMode(Mode::Normal);
    } else if (s_mode == Mode::Bedtime) {
      bedtime::tick(now);
    }
  }
  bedtime::showSleeping(home && pet.tucked() && pet.nightSleeping(), stagePetBox());   // the blanket stays on a tucked-in sleeper
  // The wardrobe (D8): closes when the pet leaves or falls asleep, on dark, and after 60 s without a touch.
  if (s_mode == Mode::Wardrobe) {
    if (s_touchDown) s_modeIdleAt = now;
    const char* why = !home || s_eggOn ? "left" : !wardrobeAllowed() ? "asleep" : s_dark ? "dark"
                    : (int32_t)(now - s_modeIdleAt) >= (int32_t)WARDROBE_IDLE_MS ? "idle" : nullptr;   // wrap-safe, as above
    if (why) {
      Serial.printf("[wardrobe] close (%s)\n", why);
      setMode(Mode::Normal);
    } else {
      wardrobe::tick(now);         // a locked tile's wiggle
    }
  }

  // The games run on their own tick (the care clock is frozen): they end on their own when the round is over.
#ifdef DEBUG_KEYS
  if (s_mode == Mode::Catch) {   // synthetic finger: sweeps the width so a debug round catches something (a real one steers)
    const int sx = 160 + (int)(130.f * sinf((float)now / 600.f));
    if (catch_game::tick(now, true, s_touchDown ? s_tx : sx, s_touchDown ? s_ty : 200)) setMode(Mode::Normal);
  }
  else if (s_mode == Mode::Memory && s_dbgMemSolve) { memory_game::debugSolve(6); s_dbgMemSolve = false; }
#else
  if (s_mode == Mode::Catch && catch_game::tick(now, s_touchDown, s_tx, s_ty)) setMode(Mode::Normal);
#endif
  if (s_mode == Mode::Memory && memory_game::tick(now)) setMode(Mode::Normal);

  cuddleTick(now);

  // The growing-up party: waits for the plain home screen (Normal mode: no bath, bedtime or game)
  // + home + awake + nothing playing + a touch (D7).
  if (s_party.active) {
    tickParty(now);
  } else if (s_mode == Mode::Normal && home && s_touchDown && life::named(activeLife()) && !ideaJoyBusy() && !slp.active && !pet.napping() &&
             !pet.nightSleeping() && !eat.active && !play_.active && !cln.active && pet_view::visible()) {
    // A growing-up party first; a milestone (D3) only after it, once its banners have gone (a touch later). Both
    // wait for an empty banner queue (3 deep; a grown-up's party queues 2): a touch after the banners drain.
    if (life::partyPending(activeLife())) { if (!fx::bannerBusy()) startParty(now); }
    else if (const uint8_t m = milestoneDue()) { if (!fx::bannerBusy()) startMilestoneParty(now, m); }
  }
  ideaJoyTick(now, home);  // today's idea came true: hearts, dance, banners (fresh-days-and-wardrobe D5)
  revealTick(now, home);   // the morning reveal: at a touch, after a party (grove-and-rooms D13)
  revealBurstTick(now);    // ... and its sparkle, once the Grove is shown when it played elsewhere

  lifeBehaviourTick(now, home);

  // Care-state changes beyond the meters (weight, sick, away, timers) also persist.
  static CareState lastCare = pet.state();
  const CareState cs = pet.state();
  if (cs.weight != lastCare.weight || cs.sick != lastCare.sick || cs.away != lastCare.away ||
      cs.zeroMin != lastCare.zeroMin || cs.sickMin != lastCare.sickMin || cs.sickCares != lastCare.sickCares ||
      cs.tucked != lastCare.tucked || cs.missedBedtime != lastCare.missedBedtime) {
    if (cs.weight != lastCare.weight || cs.sick != lastCare.sick || cs.away != lastCare.away ||
        cs.tucked != lastCare.tucked || cs.missedBedtime != lastCare.missedBedtime) {
      // Snack, play or drift: the body widens / slims smoothly (visible-weight D4). Before the log, so
      // the [care] line shows the new width.
      if (cs.weight != lastCare.weight) pet_view::setBodyWidth(care::bodyWidth(cs.weight), WIDTH_TWEEN_MS, now);
      logCare("change");
    }
    lastCare = cs;
    save::markDirty();
  }

  // Heartbeat: keep the saved last-seen <= 5 min stale while the clock is known (D8).
  static uint32_t nextHeartbeat = care::HEARTBEAT_SAVE_MS;
  if ((int32_t)(now - nextHeartbeat) >= 0) {   // wrap-safe; the deadline moves on even while the clock is unknown
    nextHeartbeat = now + care::HEARTBEAT_SAVE_MS;
    if (s_timeSynced) save::markDirty();
  }

  // (Clock unknown: the offline nap after NAP_AFTER_MS untouched is applied by chargeCare.)

  // A pending read whose Reading is over (books D3): after this pass's pose write, so a trick it
  // announces is not reset by the Reading -> mood change.
  if (s_read.pending && pet.emotion() != Emotion::Reading) finishRead(now);

  play_save::tick(now);
  grove_save::tick(now);  // the grove's minute counter + day clock (≤ once / 15 min; events are written at once)
  grove_view::set(grove_save::rec(activeSpeciesIndex()).goodDays);   // the unlocks follow a credit, a swap, '+' (no-op unless changed)
  grove_view::tick(now);  // an unlock's reaction (sway, ripple, lit window, wiggle)
  grove_view::showBall(home && !s_eggOn && !(play_.active && play_.kind == PLAY_KICK));   // the resting ball hides while the kick runs
  showOffTick(now, home); // a show-off trick in the Grove now and then (D11)
  visitorTick(now, home); // the day's visitor: shown or not, the pet's eyes on it, met and leaving (fresh-days-and-wardrobe D7)
  weatherTick();                  // the weather in the Grove (change-only)
  save::tick(now, pet);   // persist on change, throttled (≤ once / 5 s)

  pet_view::tick(now, s_touchDown, s_tx, s_ty);   // rig: breathe, blink, eyes follow the finger
  { int sx, sy; if (pet_view::takeTrickSpark(sx, sy)) fx::burst(fx::Particle::Spark, sx, sy + 20, 4, 70); }   // a trick's "wow"
  if (pet_view::takeVisitCue()) visitArrived(now);   // a visit reached its unlock: the unlock reacts in sync
  gift::tick(now);                // the worn accessory follows the head (after the rig moved it)
#ifdef DEBUG_KEYS
  pet_view::debugStats(now);
  frame_prof::tick(now);
#endif
  decor::tick(now, !s_dimmed && !s_dark && s_mode != Mode::Wardrobe);   // the day's greeting banner: first time the screen is bright (picker is closed here; not over the wardrobe)
  fx::tick(now);                  // particles, bubble, banner (loop clock; no lv_anim)
  hud::tick(now);                 // the low-need hop
  actionbar::tick(now);           // a resting button's wiggle (loop clock; no lv_anim)
  stars::tick(now);               // an earned star's slot twinkle (loop clock)
  lvglPass();                     // input (button events) + render what changed (nothing while dark)
  if (s_wrHeapLog && --s_wrHeapLog == 0)   // the closed wardrobe's panel is gone by now (deleted async)
    Serial.printf("[wardrobe] heap %u closed\n", (unsigned)ESP.getFreeHeap());

  delay(s_loopDelay);
}
