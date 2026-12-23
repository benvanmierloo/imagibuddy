#include "holidays.h"
#include "https_get.h"
#include "settings.h"
#include <Arduino.h>
#include <string.h>
#include <time.h>

bool school_holidays::fetch(uint32_t budgetMs) {
  holidays::Record r = settings::school();
  if (!r.country[0]) return false;
  const time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  const uint32_t today = (uint32_t)(lt.tm_year + 1900) * 10000 + (uint32_t)(lt.tm_mon + 1) * 100 + (uint32_t)lt.tm_mday;
  // The region and the dates, and nothing else that says who asks.
  char url[240];
  if (!holidays::address(r, HOLIDAYS_URL, today, url, sizeof(url))) { Serial.println("[holidays] the address doesn't fit"); return false; }
  holidays::Parser parser;
  const bool ok = https_get::get("holidays", url, holidays::BODY_MAX, budgetMs,
                                 [](void* p, char c) { return ((holidays::Parser*)p)->feed(c); }, &parser, "text/csv");
  if (!ok) return false;
  const holidays::Record before = r;
  if (!parser.finish(r)) { Serial.printf("[holidays] %s\n", parser.refused() ? "not a list of holidays" : "none known: the kept list stays"); return false; }
  settings::saveSchool(r);
  return memcmp(&before, &r, sizeof(r)) != 0;
}
