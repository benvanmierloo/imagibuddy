#pragma once
#include <stdint.h>
#include "../core/life.h"

// Wardrobe record (fresh-days-and-wardrobe D1): NVS key "wardrobe" in the "giraffe" namespace, with its
// own magic and version, apart from the "pet", "life", "play" and "grove" blobs (the life records' layout
// stays as it is). One life::WardrobeRec per registry slot: the last milestone celebrated, the milestone
// pieces, the ideas come true, the other styles' accessories and their counts, and the worn choice.
// All zero = fresh = as before the wardrobe (no milestone, nothing earned, the newest gift worn).
//
// Read once at boot, right after save::restoreLife: absent or unknown data starts fresh (no boot loop) and
// is written at once, so the next boot loads it. Afterwards written only by commit(), on rare events (a
// party, a wardrobe choice, a present, a grown-up's counted care toward another style: at most 4 an hour per
// kind). Factory reset erases all NVS, so this key goes with it.
namespace wardrobe_save {

void begin();                              // load (sanitized) or fresh; logs "[wardrobe] load v1" / "[wardrobe] fresh ..." and one line per animal
life::WardrobeRec& rec(int slot);          // the slot's record: edit it, then commit()
void clear(int slot);                      // the slot back to fresh (a new life); commit() to persist
void commit();                             // persist at once
// One line: "[wardrobe] <species> ms=M pieces=0xMS ideas=N style=0xS counts=a/b/c/d worn=W owned=0xMASK (why)",
// W = the saved choice (0 auto, 1..16 a piece, 255 nothing); owned needs the slot's life gifts.
void log(int slot, uint8_t gifts, const char* why);

}  // namespace wardrobe_save
