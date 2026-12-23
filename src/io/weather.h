#pragma once
#include "../core/forecast.h"

// The kept forecast (real-weather D1, D3, D5): read once a night for the home town, NVS "weather"/"fc". Any failure is
// the same as "no news": what was kept stays until it runs out, and then the random weather is back.

#ifndef WEATHER_URL     // https://host[:port]/path without a query, so a test build can point at another server
#define WEATHER_URL "https://api.open-meteo.com/v1/forecast"
#endif

namespace weather {

// One request (io/https_get: its conditions hold here too) within budgetMs. Only with a home town.
void fetch(uint32_t budgetMs);

// The kept forecast when it is for the present home town, else nullptr. NVS is read once, on the first call.
const forecast::Forecast* current();

// forecast::dayMax over it; the first look of a day is saved.
bool dayMax(int64_t utc, int tzMin, uint16_t groveDay, int& maxC);

bool keep(const forecast::Forecast& f);   // replaces it (the first one comes from the setup page)
void drop();                              // another home town, or none

#ifdef DEBUG_KEYS
void debugNextHour();                     // '`': the kept forecast an hour further on (RAM only)
#endif

}  // namespace weather
