#include "settings.h"
#include "care_config.h"
#include <Arduino.h>
#include <Preferences.h>
#include <nvs_flash.h>
#include <esp_system.h>
#include <string.h>

namespace {
const char*   NS = "setup";
const char*   KEY = "cfg";
const uint8_t MAGIC = 0x53, VERSION = 2, VERSION_V1 = 1;
enum : uint8_t { F_COMPLETE = 1 << 0, F_HOLIDAY = 1 << 1, F_SEEDED = 1 << 2 };

// The live blob (per-day-school-times D3): per-weekday school times.
struct SettingsV2 {
  uint8_t magic, version, flags, pad;
  setup_rules::SetupValues v;
};
static_assert(sizeof(SettingsV2) == 308, "settings v2 layout is fixed (on-device blobs): bump VERSION to change it");

// FROZEN: the v1 blob (one school window for all days), only read at boot and upgraded.
struct SettingsV1 {
  uint8_t magic, version, flags, pad;
  setup_rules::SetupValuesV1 v;
};
static_assert(sizeof(SettingsV1) == 284, "settings v1 layout is frozen (on-device blobs)");

SettingsV2 s_blob;
bool s_present = false;

bool write() {
  Preferences p;
  if (!p.begin(NS, false)) { Serial.println("[setup] settings: NVS open FAILED"); return false; }
  const size_t n = p.putBytes(KEY, &s_blob, sizeof(s_blob));
  p.end();
  s_present = n == sizeof(s_blob);
  Serial.printf("[setup] settings: write %s (%u B, flags 0x%02X)\n", s_present ? "ok" : "FAILED",
                (unsigned)sizeof(s_blob), s_blob.flags);
  return s_present;
}

bool setFlag(uint8_t f, bool on) {
  if (!s_present) return false;
  const uint8_t was = s_blob.flags;
  s_blob.flags = on ? (s_blob.flags | f) : (s_blob.flags & ~f);
  return s_blob.flags == was ? true : write();
}

void reset() {
  s_blob = {};
  s_blob.v = setup_rules::emptyValues();
  s_present = false;
}
}  // namespace

namespace settings {

// Reads the blob: a v2 blob as is, or a 284 B v1 blob converted in RAM (D3). Writes nothing:
// the next save()/flag change stores v2. The v2 blob is read straight into s_blob (no second
// 308 B copy on the stack); only the v1 path uses a 284 B local.
void begin() {
  reset();
  bool upgraded = false;
  Preferences p;
  if (p.begin(NS, true)) {               // read-only open fails cleanly when the namespace is new
    const size_t len = p.getBytesLength(KEY);
    if (len == sizeof(SettingsV2)) {
      s_present = p.getBytes(KEY, &s_blob, sizeof(s_blob)) == sizeof(s_blob) && s_blob.magic == MAGIC &&
                  s_blob.version == VERSION;
    } else if (len == sizeof(SettingsV1)) {
      SettingsV1 b1;
      if (p.getBytes(KEY, &b1, sizeof(b1)) == sizeof(b1) && b1.magic == MAGIC && b1.version == VERSION_V1) {
        // The RAM header is v2 at once: setFlag() writes s_blob as it stands, and a v1-stamped
        // 308 B blob would be ignored next boot (= a wiped device).
        s_blob.magic = MAGIC;
        s_blob.version = VERSION;
        s_blob.flags = b1.flags;           // complete, holiday, seeded
        s_blob.pad = 0;
        s_blob.v = setup_rules::upgradeV1(b1.v);
        s_present = upgraded = true;
      }
    }
    if (!s_present) {
      reset();                             // a rejected read may have left bytes in s_blob
      if (len) Serial.printf("[setup] settings: unknown blob (%u B) ignored\n", (unsigned)len);
    }
    p.end();
  }
  if (s_present) {
    setup_rules::SetupValues& v = s_blob.v;   // never trust a stored string's terminator
    v.childName[sizeof(v.childName) - 1] = 0;
    v.ssid[sizeof(v.ssid) - 1] = 0;
    v.pass[sizeof(v.pass) - 1] = 0;
    v.tzIana[sizeof(v.tzIana) - 1] = 0;
    v.tzPosix[sizeof(v.tzPosix) - 1] = 0;
  }
  if (upgraded) Serial.println("[setup] settings: v1 upgraded");
  if (!s_present) Serial.println("[setup] settings: none");
  else
    Serial.printf("[setup] settings: complete=%d seeded=%d lang=%s network=%s\n", complete(), seeded(),
                  s_blob.v.lang == UI_LANG_EN ? "EN" : "NL", s_blob.v.ssid[0] ? "set" : "none");
}

bool present() { return s_present; }
bool complete() { return s_present && (s_blob.flags & F_COMPLETE); }
bool holidayPending() { return s_present && (s_blob.flags & F_HOLIDAY); }
bool seeded() { return s_present && (s_blob.flags & F_SEEDED); }

const setup_rules::SetupValues& values() { return s_blob.v; }

bool save(const setup_rules::SetupValues& v) {
  if (!s_present) s_blob.flags = 0;
  s_blob.magic = MAGIC;
  s_blob.version = VERSION;
  s_blob.pad = 0;
  s_blob.v = v;
  return write();
}

bool saveNetwork(const char* ssid, const char* pass) {
  if (s_present && strcmp(ssid, s_blob.v.ssid) == 0 && strcmp(pass, s_blob.v.pass) == 0) return true;
  setup_rules::SetupValues v = s_blob.v;    // (emptyValues() while nothing is stored)
  strlcpy(v.ssid, ssid, sizeof(v.ssid));
  strlcpy(v.pass, pass, sizeof(v.pass));
  return save(v);
}

bool setComplete(bool on) { return setFlag(F_COMPLETE, on); }
bool setHolidayPending(bool on) { return setFlag(F_HOLIDAY, on); }
bool setSeeded(bool on) { return setFlag(F_SEEDED, on); }

bool forget() {
  Preferences p;
  if (!p.begin(NS, false)) return false;
  const bool ok = p.remove(KEY);
  p.end();
  s_present = false;
  s_blob = {};
  s_blob.v = setup_rules::emptyValues();
  Serial.printf("[setup] settings: forgotten (%s)\n", ok ? "ok" : "nothing stored");
  return ok;
}

const char* childName() { return s_present ? s_blob.v.childName : ""; }

bool birthday(uint8_t& month, uint8_t& day) {   // no stored birthday = none (setup_rules::birthday)
  return setup_rules::birthday(s_present ? s_blob.v : setup_rules::emptyValues(), month, day);
}

uint8_t language() { return s_present ? s_blob.v.lang : (uint8_t)UI_DEFAULT_LANG; }
const char* posixTz() { return s_present ? s_blob.v.tzPosix : ""; }
// --- the home town ---
static const char* TOWN_KEY = "place";
struct TownBlob { uint8_t magic, version; place::Place p; };
static const uint8_t TOWN_MAGIC = 0x50, TOWN_VERSION = 1;   // 'P'
static place::Place s_town = {};
static bool s_townLoaded = false;

const place::Place& town() {
  if (s_townLoaded) return s_town;
  s_townLoaded = true;
  Preferences p;
  if (!p.begin(NS, true)) return s_town;
  TownBlob b = {};
  if (p.isKey(TOWN_KEY) && p.getBytes(TOWN_KEY, &b, sizeof(b)) == sizeof(b) && b.magic == TOWN_MAGIC &&
      b.version == TOWN_VERSION && place::valid(b.p)) s_town = b.p;
  p.end();
  Serial.printf("[setup] home town: %s\n", s_town.country[0] ? "set" : "none");   // (never its name: logs get shared)
  return s_town;
}

bool saveTown(const place::Place& t) {
  s_townLoaded = true;
  s_town = t;
  Preferences p;
  if (!p.begin(NS, false)) return false;
  const TownBlob b = {TOWN_MAGIC, TOWN_VERSION, t};
  const bool ok = !t.country[0] ? !p.isKey(TOWN_KEY) || p.remove(TOWN_KEY) : p.putBytes(TOWN_KEY, &b, sizeof(b)) == sizeof(b);
  p.end();
  Serial.printf("[setup] home town: %s%s\n", t.country[0] ? "stored" : "removed", ok ? "" : " (NVS write FAILED)");
  return ok;
}

float lat() { return (town().country[0] ? town().lat100 : s_blob.v.lat100) / 100.0f; }
float lon() { return (town().country[0] ? town().lon100 : s_blob.v.lon100) / 100.0f; }

bool home(int16_t& lat10, int16_t& lon10) {
#ifdef WEATHER_TEST_PLACE   // developer only: -DWEATHER_TEST_PLACE=511,37 = this position (tenths of a degree) is home without a town
  static const int16_t P[2] = {WEATHER_TEST_PLACE};
  if (!town().country[0]) { lat10 = P[0]; lon10 = P[1]; return true; }
#endif
  if (!town().country[0]) return false;
  lat10 = (int16_t)place::tenths(town().lat100);
  lon10 = (int16_t)place::tenths(town().lon100);
  return true;
}

// --- the school region and its holidays ---
static const char* SCHOOL_KEY = "hols";
struct SchoolBlob { uint8_t magic, version, pad[2]; holidays::Record r; };
static_assert(sizeof(SchoolBlob) == 152, "a saved layout");
static const uint8_t SCHOOL_MAGIC = 0x48, SCHOOL_VERSION = 1;   // 'H'
static holidays::Record s_school = {};
static bool s_schoolLoaded = false;

const holidays::Record& school() {
  if (s_schoolLoaded) return s_school;
  s_schoolLoaded = true;
  Preferences p;
  if (!p.begin(NS, true)) return s_school;
  SchoolBlob b = {};
  if (p.isKey(SCHOOL_KEY) && p.getBytes(SCHOOL_KEY, &b, sizeof(b)) == sizeof(b) && b.magic == SCHOOL_MAGIC &&
      b.version == SCHOOL_VERSION && holidays::valid(b.r)) s_school = b.r;
  p.end();
  Serial.printf("[holidays] school region: %s, %d holidays known\n", s_school.country[0] ? "set" : "none", s_school.count);   // (never which one)
  return s_school;
}

bool saveSchool(const holidays::Record& r) {
  if (memcmp(&school(), &r, sizeof(r)) == 0) { Serial.println("[holidays] unchanged: not written"); return true; }
  s_school = r;
  Preferences p;
  if (!p.begin(NS, false)) return false;
  const SchoolBlob b = {SCHOOL_MAGIC, SCHOOL_VERSION, {0, 0}, r};
  const bool ok = !r.country[0] ? !p.isKey(SCHOOL_KEY) || p.remove(SCHOOL_KEY) : p.putBytes(SCHOOL_KEY, &b, sizeof(b)) == sizeof(b);
  p.end();
  Serial.printf("[holidays] %s, %d holidays%s\n", r.country[0] ? "stored" : "region removed", r.count, ok ? "" : " (NVS write FAILED)");
  return ok;
}

care::Schedule schedule() {   // emptyValues() -> the defaults
  care::Schedule s = setup_rules::schedule(s_blob.v);
  holidays::merge(s, school());
  return s;
}

}  // namespace settings

namespace settings {
void factoryReset() {
  Serial.println("[boot] factory reset: erasing NVS");
  Serial.flush();
  nvs_flash_deinit();
  const esp_err_t e = nvs_flash_erase();
  Serial.printf("[boot] nvs erase: %s\n", e == ESP_OK ? "ok" : "FAILED");
  Serial.flush();
  esp_restart();
  for (;;) {}
}
}  // namespace settings
