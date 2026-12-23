#pragma once

// Pure solar / sky-phase math — no Arduino, TFT or FS headers, so this compiles
// and unit-tests under env:native (AD-1). The render layer (ui) owns the live
// palette + phase-id holder (AD-10); this module only computes the numbers.

// Eight discrete sky-COLOUR phases, warm-cool-warm across the day. The sun's
// position is a SEPARATE continuous arc (sunPos), not tied to the phase.
enum SkyPhase {
  PHASE_NIGHT, PHASE_DAWN, PHASE_SUNRISE, PHASE_MORNING,
  PHASE_DAY, PHASE_AFTERNOON, PHASE_SUNSET, PHASE_DUSK,
};

// Map a local time (minutes from midnight) to a colour phase, using shoulders
// around sunrise/sunset.
SkyPhase skyPhaseFor(int nowMin, int sunriseMin, int sunsetMin);

// The sun's arc: true from sunrise to sunset, with its screen (cx,cy); false (cx,cy untouched) at night,
// when the moon stands at its own fixed place (core/moon has its shape, the render layer its place).
bool sunPos(int nowMin, int sunriseMin, int sunsetMin, int& cx, int& cy);

// NOAA almanac sunrise/sunset -> local minutes from midnight. tzOffsetMin is
// minutes east of UTC (includes DST). Recompute once per day.
void solarTimes(int year, int month, int day, float lat, float lon,
                int tzOffsetMin, int& sunriseMin, int& sunsetMin);
int tzOffsetMinutes();           // for solarTimes: now, in the zone that is set (TZ)
