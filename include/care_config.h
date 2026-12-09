#pragma once

// Compiled-in care settings (kind-care-rules D11). Each one is #ifndef-guarded so
// a -D build flag can override it. No Arduino includes: env:native compiles this.
// These are the fallbacks; first-time-setup lets a grown-up override them at runtime.

// School days as a weekday bitmask, Sun = bit 0 .. Sat = bit 6. Default Mon-Fri.
#ifndef CARE_SCHOOL_DAYS
#define CARE_SCHOOL_DAYS 0x3E
#endif

// School window, minutes after local midnight: 08:30 .. 15:30 (end exclusive).
#ifndef CARE_SCHOOL_START_MIN
#define CARE_SCHOOL_START_MIN 510
#endif
#ifndef CARE_SCHOOL_END_MIN
#define CARE_SCHOOL_END_MIN 930
#endif

// Night window, minutes after local midnight: bedtime 20:00 .. wake 07:00 (wraps midnight).
#ifndef CARE_BEDTIME_MIN
#define CARE_BEDTIME_MIN 1200
#endif
#ifndef CARE_WAKE_MIN
#define CARE_WAKE_MIN 420
#endif

// The birthday when none is stored in the settings: month 0 = none (no decoration, no
// banner). The real date comes from the setup page (or SEED_BIRTHDAY on a dev build); a
// build flag may set one. No core care rule uses it; the decorations read it.
#ifndef CARE_BIRTHDAY_MONTH
#define CARE_BIRTHDAY_MONTH 0
#endif
#ifndef CARE_BIRTHDAY_DAY
#define CARE_BIRTHDAY_DAY 0
#endif

// UI language at boot (ui-text). UI_LANG_NL / UI_LANG_EN; Dutch by default.
// first-time-setup persists a choice and calls setLanguage() at boot.
#define UI_LANG_NL 0
#define UI_LANG_EN 1
#ifndef UI_DEFAULT_LANG
#define UI_DEFAULT_LANG UI_LANG_NL
#endif

// Power saving (power-saving D2/D7). Idle chain after the last activity: Dozing at
// DOZE_AFTER_MS, Dimmed DIM_AFTER_DOZE_MS later, Dark DARK_AFTER_DIM_MS after that.
// Lights-out (tuck-in) goes Dimmed at once and Dark after LIGHTS_OUT_DARK_MS.
#ifndef DOZE_AFTER_MS
#define DOZE_AFTER_MS 150000
#endif
#ifndef DIM_AFTER_DOZE_MS
#define DIM_AFTER_DOZE_MS 30000
#endif
#ifndef DARK_AFTER_DIM_MS
#define DARK_AFTER_DIM_MS 60000
#endif
#ifndef LIGHTS_OUT_DARK_MS
#define LIGHTS_OUT_DARK_MS 60000
#endif
// Nightly quiet time check, minutes after local midnight (03:00 default; must lie in the night window).
// The spec text says 180 as the default.
#ifndef TIME_CHECK_MIN
#define TIME_CHECK_MIN 180
#endif

// Battery (battery-awareness D2, D5). main.cpp reads the cell on IO34 through the board's divider;
// the level thresholds live in src/core/battery.h. BATTERY_SCALE turns the pin's millivolts into cell
// millivolts: 2.000 for the board's 100k/100k divider, then set per board after the multimeter check
// (docs/development-guide.md, "Battery calibration"). A flag gives a float: -DBATTERY_SCALE=2.035f.
#ifndef BATTERY_SCALE
#define BATTERY_SCALE 2.000f
#endif
// How often the cell is read while the screen is lit (every dark wake reads too). A short capture
// sets it lower, e.g. -DBATTERY_READ_MS=5000.
#ifndef BATTERY_READ_MS
#define BATTERY_READ_MS 30000
#endif
// The red blink (D5) is a build option, off by default: in the case the cell covers the LED on the back of the
// board, so nobody would see it. 0 = the LED stays off and the device never wakes to blink; 1 = it blinks.
#ifndef BATTERY_BLINK
#define BATTERY_BLINK 0
#endif
// The red blink's period while the level is VeryLow or Empty (D5), when BATTERY_BLINK is 1.
#ifndef BATTERY_BLINK_MS
#define BATTERY_BLINK_MS 60000
#endif
// How long each red blink stays on. 2 s, because an 80 ms flash through the LED's 1k was too faint to notice
// on the device. Dark, the wake stays up that long (a blocking delay, the panel asleep).
#ifndef BATTERY_BLINK_ON_MS
#define BATTERY_BLINK_ON_MS 2000
#endif
// While the battery is empty, the dark timer wakes this often to read the cell (D6, DarkTimer::BatteryCheck),
// so charging is noticed without a tap. A short capture sets it lower, e.g. -DBATTERY_CHECK_MS=30000.
#ifndef BATTERY_CHECK_MS
#define BATTERY_CHECK_MS 300000
#endif
