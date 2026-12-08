#pragma once
#include <stdint.h>

// NVS persistence (AD-8, kind-care-rules D8). Versioned fixed struct holding a
// PER-SPECIES care block (needs, poop, weight, sick/away/bedtime flags, sick
// timers) for every animal, plus the active-species id and a last-seen time.
// Each animal keeps its own life across swaps and power loss (FR12). Throttled
// to <= once / 5 s, restore-as-is. A v1 save (magic 0x69) is migrated once.

#include "../core/life.h"

class Pet;
struct CareState;
namespace herd { class Herd; }

namespace save {
  void begin();                                       // open the NVS namespace
  void restore(Pet& pet);                             // load/migrate blob, set active species, load its block
  void captureActive(const Pet& pet);                 // store the active species' block (call before a swap)
  void loadActive(Pet& pet);                          // load the active species' block into pet (after a swap)
  void writeNow(const Pet& pet);                      // capture active + every live herd slot, persist immediately

  // Every hatched animal (every-animal-alive D6). The herd is attached at boot, AFTER it was loaded from
  // these blocks: from then on every write captures `pet` (the active slot) plus the herd's offScreen()
  // slots, never the herd's copy of the active slot. Before attachHerd only `pet` is captured.
  CareState slotState(int slot);                      // a slot's saved block (the herd's starting point at boot)
  void captureSlot(int slot, const Pet& p);           // store p as that slot's block (no write)
  void attachHerd(const herd::Herd* h);
  void markDirty();                                   // note state changed since last write
  void tick(uint32_t now, const Pet& pet);            // throttled write (<= once / 5 s, only when dirty)
  void flushIfDirty(uint32_t now, const Pet& pet);    // unthrottled write when dirty, clears it (before each dark sleep)
  void setClockKnown(bool known);                     // every write stamps last-seen = time(nullptr), or 0 if unknown
  uint32_t lastSeen();                                // last-seen UTC as restored/last written (0 = unknown)

  // Life records (hatch-and-grow D4): NVS key "life", with its own magic, version and dirty
  // flag, kept apart from the care blob (neither reads or writes the other). One record per
  // registry slot. Call restoreLife after restore().
  void restoreLife(Pet& pet);                         // load, or fresh (panda = egg and made active, others unstarted)
  life::LifeRec& lifeRec(int slot);                   // the slot's record: edit it, then markLifeDirty()
  bool lifeFresh();                                   // true when restoreLife just created fresh records
  void markLifeDirty();                               // written by tick() (<= once / 5 s) or writeNow()
  void writeLifeNow();                                // persist the life blob at once
}
