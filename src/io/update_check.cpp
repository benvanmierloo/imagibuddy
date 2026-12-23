#include "update_check.h"
#include "https_get.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

using version::Version;

namespace {

const int BODY_MAX = 32;       // a version and a line end; anything longer is not one

// --- the remembered version ---
Version s_latest = {0, 0, 0};  // 0.0.0 = none
bool    s_loaded = false;

uint64_t pack(const Version& v) { return ((uint64_t)v.major << 32) | ((uint64_t)v.minor << 16) | v.patch; }

void load() {
  if (s_loaded) return;
  s_loaded = true;
  Preferences p;
  if (!p.begin("update", true)) return;   // fails cleanly while the namespace is new
  const uint64_t u = p.getULong64("latest", 0);
  p.end();
  s_latest = {(uint16_t)(u >> 32), (uint16_t)(u >> 16), (uint16_t)u};
}

void remember(const Version& v) {
  load();
  if (pack(v) == pack(s_latest)) return;
  s_latest = v;
  Preferences p;
  const bool ok = p.begin("update", false) && p.putULong64("latest", pack(v));
  p.end();
  Serial.printf("[update] remembered %u.%u.%u%s\n", v.major, v.minor, v.patch, ok ? "" : " (NVS write FAILED)");
}

struct Body { char text[BODY_MAX]; int len; };

}  // namespace

void update_check::fetch(uint32_t budgetMs) {
  Body b = {};
  const bool ok = https_get::get("update", UPDATE_URL, BODY_MAX, budgetMs, [](void* ctx, char c) {
    Body& b = *(Body*)ctx;
    b.text[b.len++] = c;             // never past BODY_MAX: https_get counts
    return true;
  }, &b);
  if (!ok) return;                   // what was known before stays
  Version v = {0, 0, 0};
  if (!version::parse(b.text, b.len, v)) { Serial.println("[update] not a version"); return; }
  Serial.printf("[update] published %u.%u.%u, installed %s%s\n", v.major, v.minor, v.patch, FW_VERSION,
                version::newer(v, version::installed()) ? ": newer" : "");
  remember(v);
}

bool update_check::available(Version& v) {
#ifdef UPDATE_FAKE_LATEST   // developer only: -DUPDATE_FAKE_LATEST=\"9.9.9\" = that version is known, without network
  Version f;
  if (version::parse(UPDATE_FAKE_LATEST, strlen(UPDATE_FAKE_LATEST), f)) { s_latest = f; s_loaded = true; }
#endif
  load();
  if (!version::newer(s_latest, version::installed())) return false;
  v = s_latest;
  return true;
}
