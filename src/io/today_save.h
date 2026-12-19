#pragma once
#include <stdint.h>
#include "../core/today.h"

// The day's surprise record (fresh-days-and-wardrobe D1): NVS key "today" in the "giraffe" namespace, with
// its own magic and version, apart from every other blob (no other feature reads or writes it). One
// today::TodayRec per registry slot: the grove day it belongs to, the scene and idea fixed at that day's
// first look, the last three seen days' scenes, the flags (visitor met, idea done, dream told) and the
// day before's highlight for the morning dream. All zero = fresh = nothing seen, nothing done.
//
// Read once at boot, after the wardrobe: absent or unknown data starts fresh (no boot loop) and is written at
// once. Afterwards written only by commit(), on rare events: a day's first look (scene and idea fixed, the
// roll-over), a met visitor, a done idea, a told dream. Factory reset erases all NVS, so this key goes with it.
namespace today_save {

void begin();                              // load (sanitized) or fresh; logs "[today] load v1" / "[today] fresh ..."
today::TodayRec& rec(int slot);            // the slot's record: edit it, then commit()
void clear(int slot);                      // the slot back to fresh (a new life); commit() to persist
void commit();                             // persist at once
// One line: "[today] <species> day=D scene=<name> idea=<name> flags=0xF (met M done D told T) recent=a/b/c
// prev=0xHH@P (why)" (recent and the scene by name, prev = the highlight and its day).
void log(int slot, const char* why);

}  // namespace today_save
