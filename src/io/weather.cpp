#include "weather.h"
#include "https_get.h"
#include "settings.h"
#include <Arduino.h>
#include <Preferences.h>

using forecast::Forecast;

namespace {

constexpr uint8_t MAGIC = 0x46, VERSION = 1;   // 'F'
struct Blob { uint8_t magic, version; uint16_t size; Forecast f; };

Forecast s_f = {};
bool s_loaded = false;

void load() {
  if (s_loaded) return;
  s_loaded = true;
#ifdef WEATHER_FAKE   // developer only: this forecast from the present hour on, without network or home town
#ifndef WEATHER_FAKE_TEMP
#define WEATHER_FAKE_TEMP 12
#endif
  if (!forecast::fromLetters(WEATHER_FAKE, time(nullptr), WEATHER_FAKE_TEMP, 0, 0, s_f)) Serial.println("[weather] WEATHER_FAKE: a letter it doesn't know");
  return;
#endif
  Preferences p;
  if (!p.begin("weather", true)) return;       // fails cleanly while the namespace is new
  Blob b = {};
  const bool ok = p.getBytes("fc", &b, sizeof(b)) == sizeof(b) && b.magic == MAGIC && b.version == VERSION &&
                  b.size == sizeof(Forecast) && forecast::valid(b.f);
  p.end();
  if (ok) s_f = b.f;
  Serial.printf("[weather] kept forecast: %d hours from %lu\n", s_f.count, (unsigned long)s_f.firstHour * 3600);
}

bool save() {
  const Blob b = {MAGIC, VERSION, sizeof(Forecast), s_f};
  Preferences p;
  const bool ok = p.begin("weather", false) && p.putBytes("fc", &b, sizeof(b)) == sizeof(b);
  p.end();
  if (!ok) Serial.println("[weather] NVS write FAILED");
  return ok;
}

}  // namespace

const Forecast* weather::current() {
  load();
#ifndef WEATHER_FAKE
  int16_t lat10, lon10;
  if (!settings::home(lat10, lon10) || lat10 != s_f.lat10 || lon10 != s_f.lon10) return nullptr;
#endif
  return s_f.count ? &s_f : nullptr;
}

bool weather::dayMax(int64_t utc, int tzMin, uint16_t groveDay, int& maxC) {
  bool changed;
  if (!current() || !forecast::dayMax(s_f, utc, tzMin, groveDay, maxC, changed)) return false;
  if (changed) {
    Serial.printf("[weather] day %u: at most %d C\n", (unsigned)groveDay, maxC);
#ifndef WEATHER_FAKE
    save();
#endif
  }
  return true;
}

bool weather::keep(const Forecast& f) {
  s_loaded = true;
  s_f = f;
  return save();
}

void weather::drop() {
  s_loaded = true;
  s_f = {};
  Preferences p;
  if (p.begin("weather", false)) p.clear();
  p.end();
  Serial.println("[weather] forecast dropped");
}

#ifdef DEBUG_KEYS
void weather::debugNextHour() {
  if (!current()) { Serial.println("[weather] DEBUG: no forecast"); return; }
  s_f.firstHour--;
  Serial.printf("[weather] DEBUG: hour %ld of %d\n", (long)(time(nullptr) / 3600 - s_f.firstHour), s_f.count);
}
#endif

void weather::fetch(uint32_t budgetMs) {
  int16_t lat10, lon10;
  if (!settings::home(lat10, lon10)) return;
  // Rounded to a tenth of a degree, and nothing else that says who asks: two families in one town send the same bytes.
  char url[240];
  const auto deg = [](char* out, size_t n, int v) { snprintf(out, n, "%s%d.%d", v < 0 ? "-" : "", abs(v) / 10, abs(v) % 10); };
  char lat[8], lon[8];
  deg(lat, sizeof(lat), lat10);
  deg(lon, sizeof(lon), lon10);
  snprintf(url, sizeof(url), WEATHER_URL "?latitude=%s&longitude=%s&hourly=weather_code,temperature_2m,wind_gusts_10m"
                             "&forecast_hours=%d&timeformat=unixtime&format=csv", lat, lon, forecast::HOURS_MAX);
  forecast::Parser parser;
  const bool ok = https_get::get("weather", url, forecast::BODY_MAX, budgetMs,
                                 [](void* p, char c) { return ((forecast::Parser*)p)->feed(c); }, &parser);
  Forecast f;
  if (!ok) return;
  if (!parser.finish(lat10, lon10, f)) { Serial.println("[weather] not a forecast"); return; }
  Serial.printf("[weather] %d hours from %lu%s\n", f.count, (unsigned long)f.firstHour * 3600, forecast::covers(f, time(nullptr)) ? "" : " (NOT covering now)");
  keep(f);
}
