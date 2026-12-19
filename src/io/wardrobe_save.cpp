#include "wardrobe_save.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "../species/registry.h"

namespace {
  const int     MAX_SP         = 8;         // same fixed capacity as the care, life, play and grove blobs
  const uint8_t WARDROBE_MAGIC = 0x57;      // 'W'
  const uint8_t WARDROBE_VER   = 1;

  struct WardrobeSaveV1 {
    uint8_t magic;
    uint8_t ver;
    uint8_t pad[2];
    life::WardrobeRec sp[MAX_SP];           // by registry slot (append-only)
  };
  static_assert(sizeof(WardrobeSaveV1) == 84, "wardrobe v1 blob is 84 bytes");

  Preferences    prefs;
  WardrobeSaveV1 s_rec;

  const char* slotName(int i) { return i < speciesCount() ? speciesAt(i).name : "-"; }
  void fresh() {
    memset(&s_rec, 0, sizeof(s_rec));
    s_rec.magic = WARDROBE_MAGIC;
    s_rec.ver   = WARDROBE_VER;
  }
}

void wardrobe_save::begin() {
  prefs.begin("giraffe", false);            // same namespace as save / play_save / grove_save (separate handle)
  // Dispatch on stored size + magic + version. A future version upgrades field by field here; anything
  // unknown starts fresh (no boot loop). A fresh record is written at once, so the next boot loads v1.
  const size_t len = prefs.getBytesLength("wardrobe");
  WardrobeSaveV1 buf;
  if (len == sizeof(buf) && prefs.getBytes("wardrobe", &buf, sizeof(buf)) == sizeof(buf) &&
      buf.magic == WARDROBE_MAGIC && buf.ver == WARDROBE_VER) {
    s_rec = buf;
    for (int i = 0; i < MAX_SP; i++) life::sanitize(s_rec.sp[i]);
    Serial.println("[wardrobe] load v1");
  } else {
    if (len) Serial.printf("[wardrobe] fresh (unknown record, len %u)\n", (unsigned)len);
    else Serial.println("[wardrobe] fresh (no record)");
    fresh();
    commit();
  }
}

life::WardrobeRec& wardrobe_save::rec(int slot) { return s_rec.sp[(slot >= 0 && slot < MAX_SP) ? slot : 0]; }

void wardrobe_save::clear(int slot) {
  if (slot >= 0 && slot < MAX_SP) memset(&s_rec.sp[slot], 0, sizeof(s_rec.sp[slot]));
}

void wardrobe_save::commit() { prefs.putBytes("wardrobe", &s_rec, sizeof(s_rec)); }

void wardrobe_save::log(int slot, uint8_t gifts, const char* why) {
  const life::WardrobeRec& w = rec(slot);
  Serial.printf("[wardrobe] %s ms=%u pieces=0x%X ideas=%u style=0x%X counts=%u/%u/%u/%u worn=%u owned=0x%05lX (%s)\n",
                slotName(slot), (unsigned)w.milestone, (unsigned)w.msPieces, (unsigned)w.ideasDone,
                (unsigned)w.styleGifts, (unsigned)w.styleCount[0], (unsigned)w.styleCount[1],
                (unsigned)w.styleCount[2], (unsigned)w.styleCount[3], (unsigned)w.worn,
                (unsigned long)life::ownedMask(gifts, w), why);
}
