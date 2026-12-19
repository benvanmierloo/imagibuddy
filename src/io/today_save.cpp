#include "today_save.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "../species/registry.h"

namespace {
  const int     MAX_SP      = 8;            // same fixed capacity as the care, life, play, grove and wardrobe blobs
  const uint8_t TODAY_MAGIC = 0x54;         // 'T'
  const uint8_t TODAY_VER   = 1;

  struct TodaySaveV1 {
    uint8_t magic;
    uint8_t ver;
    uint8_t pad[2];
    today::TodayRec sp[MAX_SP];             // by registry slot (append-only)
  };
  static_assert(sizeof(TodaySaveV1) == 100, "today v1 blob is 100 bytes");

  Preferences prefs;
  TodaySaveV1 s_rec;

  const char* slotName(int i) { return i < speciesCount() ? speciesAt(i).name : "-"; }
  void fresh() {
    memset(&s_rec, 0, sizeof(s_rec));
    s_rec.magic = TODAY_MAGIC;
    s_rec.ver   = TODAY_VER;
  }
}

void today_save::begin() {
  prefs.begin("giraffe", false);            // same namespace as save / play_save / grove_save / wardrobe_save
  // Dispatch on stored size + magic + version. A future version upgrades field by field here; anything
  // unknown starts fresh (no boot loop). A fresh record is written at once, so the next boot loads v1.
  const size_t len = prefs.getBytesLength("today");
  TodaySaveV1 buf;
  if (len == sizeof(buf) && prefs.getBytes("today", &buf, sizeof(buf)) == sizeof(buf) &&
      buf.magic == TODAY_MAGIC && buf.ver == TODAY_VER) {
    s_rec = buf;
    for (int i = 0; i < MAX_SP; i++) today::sanitize(s_rec.sp[i]);
    Serial.println("[today] load v1");
  } else {
    if (len) Serial.printf("[today] fresh (unknown record, len %u)\n", (unsigned)len);
    else Serial.println("[today] fresh (no record)");
    fresh();
    commit();
  }
}

today::TodayRec& today_save::rec(int slot) { return s_rec.sp[(slot >= 0 && slot < MAX_SP) ? slot : 0]; }

void today_save::clear(int slot) {
  if (slot >= 0 && slot < MAX_SP) memset(&s_rec.sp[slot], 0, sizeof(s_rec.sp[slot]));
}

void today_save::commit() { prefs.putBytes("today", &s_rec, sizeof(s_rec)); }

void today_save::log(int slot, const char* why) {
  const today::TodayRec& r = rec(slot);
  Serial.printf("[today] %s day=%u scene=%s idea=%s flags=0x%X (met %d done %d told %d) recent=%s/%s/%s prev=0x%02X@%u (%s)\n",
                slotName(slot), (unsigned)r.day, today::sceneName(r.scene), today::ideaName(r.idea),
                (unsigned)r.flags, (r.flags & today::FLAG_MET) ? 1 : 0, (r.flags & today::FLAG_DONE) ? 1 : 0,
                (r.flags & today::FLAG_TOLD) ? 1 : 0, today::sceneName(r.recent[0]), today::sceneName(r.recent[1]),
                today::sceneName(r.recent[2]), (unsigned)r.prevHighlight, (unsigned)r.prevDay, why);
}
