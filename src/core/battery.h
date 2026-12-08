#pragma once
#include <stdint.h>

// Battery model (battery-awareness D1). Hardware-free: no Arduino includes, native-tested
// (test_battery). main reads the cell (IO34, averaged, in cell millivolts) and feeds ONE
// battery::Monitor; the Monitor decides the percentage and the level, main decides what to
// show (plug thought, picker icon, red blink, empty stop).
//
// Usage:
//   battery::Monitor mon;                               // starts Unknown
//   mon.feed(mv, spreadMv, millis());                   // one averaged reading + its min-max spread
//   if (mon.level() == battery::Level::Low) ...         // percent() is -1 while Unknown
//
// Levels, in order from full to flat: Ok, Low, VeryLow, Empty (Unknown is "no fitted cell":
// it never warns). Rules, all on lasting readings ("a run" = N plausible readings in a row,
// N = RUN_READINGS), so a short dip (radio burst, backlight) changes nothing:
//
//   Enter (down):  Low when percent < LOW_PERCENT, VeryLow when percent < VERY_LOW_PERCENT,
//                  Empty when mv <= EMPTY_MV. ONE step down per run, and Empty is checked
//                  first, so a deep drop reaches Empty straight from any level. After a
//                  change the next step needs a fresh run.
//   Exit (up):     a level is left only when the run is above its threshold plus a margin:
//                  Low at percent >= LOW_PERCENT + EXIT_MARGIN_PERCENT, VeryLow at
//                  percent >= VERY_LOW_PERCENT + EXIT_MARGIN_PERCENT, Empty at
//                  mv >= EMPTY_EXIT_MV. Every reading in the run must qualify.
//   Rising, many steps at once (the chosen recovery rule): ONE run decides how far to rise.
//                  It lifts the level one step at a time for as long as the WHOLE run still
//                  satisfies the next exit condition, so it lands on the level the run
//                  supports with every exit margin honoured. Examples: Empty + 3900 mV x3
//                  -> Ok; Empty + 3600 mV x3 -> VeryLow (10%); Empty + 3680 mV x3 (23%)
//                  -> Low. The weakest reading of the run governs. Going down is slower
//                  (one step per run), going up is as fast as the evidence allows, so a cell
//                  that is charging stops asking for the plug without three runs.
//   Plausible:     2800..4500 mV and a spread <= MAX_SPREAD_MV. An implausible reading breaks
//                  any run in progress. RUN_READINGS implausible readings in a row make the
//                  level Unknown; RUN_READINGS plausible ones leave Unknown.
//   Start:         a new Monitor is Unknown. Leaving Unknown (a run of plausible readings)
//                  lands straight in the level the LATEST reading gives by the enter
//                  thresholds, with no step-by-step descent: there is no earlier level to
//                  debounce against (the boot burst of three reads settles the level, Empty
//                  included, before the first lit frame).
namespace battery {

// --- Tunable constants (retune here, nowhere else) --------------------------------------
constexpr int LOW_PERCENT         = 20;    // Low below this
constexpr int VERY_LOW_PERCENT    = 15;    // VeryLow below this
constexpr int EXIT_MARGIN_PERCENT = 5;     // leave Low / VeryLow at threshold + this
constexpr int EMPTY_MV            = 3450;  // Empty at or below this (before the cell's own cut-off)
constexpr int EMPTY_EXIT_MV       = 3600;  // leave Empty at or above this
constexpr int RUN_READINGS        = 3;     // readings in a row to change level (or Unknown)
constexpr int PLAUSIBLE_MIN_MV    = 2800;  // a fitted cell reads inside this window
constexpr int PLAUSIBLE_MAX_MV    = 4500;
constexpr int MAX_SPREAD_MV       = 150;   // min-max spread of one burst; more is "no cell"

// Resting single-cell LiPo voltage -> percent, a starting point to tune on the device. Listed
// from full to flat; piecewise linear between the points, clamped at the ends. The thresholds
// above are in percent, so retuning this table moves them together.
struct CurvePoint { int mv; int percent; };
constexpr CurvePoint CURVE[] = {
  {4200, 100}, {4100, 90}, {4000, 78}, {3900, 64}, {3800, 48}, {3750, 38},
  {3700, 27},  {3650, 17}, {3600, 10}, {3500, 3},  {3450, 0},
};
constexpr int CURVE_POINTS = static_cast<int>(sizeof(CURVE) / sizeof(CURVE[0]));

enum class Level : uint8_t { Unknown, Ok, Low, VeryLow, Empty };

// "Unknown" / "Ok" / "Low" / "VeryLow" / "Empty", for logs.
const char* levelName(Level l);

// Cell millivolts -> 0..100, integer maths, rounded to nearest. >= 4200 is 100, <= 3450 is 0.
int percentFromMv(int mv);

// The picker's battery icon (battery-awareness D4): how it fills and what colour it takes.
// Steps: 4 for >= 75%, 3 for >= 50%, 2 for >= 25%, 1 for anything above 0, else 0 (also for -1).
// Tone: None while Unknown (no icon). Red from Low down (Low, VeryLow, Empty: the level decides, so
// the icon agrees with the plug thought). Otherwise green above 40%, orange from there down.
constexpr int ICON_STEPS = 4;
constexpr int ICON_GREEN_ABOVE = 40;
enum class Tone : uint8_t { None, Green, Orange, Red };
int iconSteps(int percent);
Tone iconTone(Level level, int percent);
const char* toneName(Tone t);   // "none" / "green" / "orange" / "red", for logs

class Monitor {
public:
  // One averaged reading: cell millivolts, the min-max spread of its samples, and the time
  // (millis(); not used by the rules today, kept for the signature).
  void feed(int mv, int spreadMv, uint32_t nowMs);

  Level level() const { return level_; }
  // Percent of the latest plausible reading (0..100), or -1 while Unknown.
  int percent() const;
  // Latest plausible reading in mV, or 0 while Unknown.
  int mv() const { return level_ == Level::Unknown ? 0 : mv_; }

private:
  void settle(Level l) { level_ = l; n_ = 0; }   // a level change starts the next run afresh
  bool allEnter(Level l) const;                  // every reading of the full run enters `l`
  bool allExit(Level l) const;                   // every reading of the full run leaves `l`

  Level   level_ = Level::Unknown;
  int     mv_ = 0;               // latest plausible reading
  int     run_[RUN_READINGS] = {0};   // plausible readings in a row since the last level change
  uint8_t n_ = 0;                // how many of run_ are filled
  uint8_t bad_ = 0;              // implausible readings in a row (saturates at RUN_READINGS)
};

}  // namespace battery
