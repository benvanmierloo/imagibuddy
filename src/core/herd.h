#pragma once
#include <stdint.h>
#include "../pet.h"

// The herd (every-animal-alive D1, D3, D9): one live `Pet` per hatched animal that is NOT on screen,
// so every hatched animal follows the same `Pet` rules whether it is shown or not. Hardware-free (no
// Arduino/LVGL includes), native-tested (test_herd).
//
// main's global `pet` stays the active animal and is never held here. The herd keeps every other
// slot. Every function that ticks, flags, catches up or reads "the others" skips the active slot and
// every slot that is not live.
//
// Slot states:
//   - active: the slot main's `pet` holds (setActive / take). Skipped everywhere; its copy here is stale.
//   - live:   hatched AND held here, off screen (load / store with hatched = true). Only these tick.
//   - other:  an egg, an unstarted animal, or a slot never loaded. Frozen: nothing touches it.
// A slot is never both active and live: take() and setActive() clear live, and the save (story 2.1)
// captures `pet` plus the offScreen() slots only, so a stale copy can never be written over a saved block.
//
// Shown: the herd forces setShown(false) on everything it holds (load, store), so the grumpy
// countdown waits off screen (D5), and take() hands the pet back with setShown(true). main's own
// `pet` is never unshown by the herd (store copies it).
//
// Hatching happens on screen only (an off-screen egg is frozen and gains no warmth): the hatching
// animal is main's `pet`, given its full needs there. It becomes live at its next swap-away, through
// store(slot, pet, true). No separate "make live" call is needed.
namespace herd {

// Per-animal slot capacity: the one source of truth. The save's care and life blobs (save.cpp
// MAX_SP, static_assert there) and main's per-slot arrays (CARE_SLOTS) must equal it. Not
// actionbar::MAX_SLOTS (buttons). The registry holds at most this many animals.
constexpr int MAX_SLOTS = 8;

// The picker badge (D9): one small icon per tile. Wish values map 1:1 (Food..Medicine).
enum class Badge : uint8_t { None, House, Moon, Food, Drink, Play, Clean, Medicine };

// The one badge rule, for any pet (the active one from `pet`, the others from Herd::at):
//   not hatched -> None; at grandma's -> House; at school -> None;
//   in the night window -> Moon until tucked in, then None (a sleeper's wishes wait for morning);
//   else its wish (Medicine when sick, else the lowest need below 40), None when nothing is needed.
// "At school" is presence() == School, so an animal at grandma's shows the House in school hours too.
Badge badge(const Pet& p, bool hatched, bool nightWindow);

class Herd {
public:
  // The slot main's `pet` holds (-1 = none). Set at boot before load(), and on the egg path of a swap
  // (take() sets it itself). The new active slot stops being live: use take() for a live slot, or its
  // off-screen state is dropped.
  void setActive(int slot) {
    active_ = valid(slot) ? slot : -1;
    if (active_ >= 0) live_[active_] = false;
  }
  int  active() const { return active_; }

  // Boot: a slot's saved block becomes its live starting point (only for hatched slots; hatched =
  // false leaves the slot frozen). Starts from a fresh Pet (no runtime state from an earlier
  // occupant), restored from `s`, unshown. Refused for the active slot. main then feeds the world
  // flags (setNight / setSchool / setRate) as it does for `pet`.
  void load(int slot, const CareState& s, bool hatched);

  // Swap away: keep the whole object (accumulators, school remainder, grumpy countdown, night level).
  // Forces setShown(false) and setStageNap(false) on the stored copy (D10: off-screen animals take no
  // stage nap). live = hatched: an egg swapped away stays frozen. If `slot` was the active slot, the
  // herd has no active slot until take() / setActive().
  void store(int slot, const Pet& p, bool hatched);

  // Swap in: `slot` becomes the active slot. If the herd held it live, `out` gets the whole object
  // with setShown(true), the slot stops being live, and it returns true. Otherwise (an egg, a first
  // pick) it returns false and leaves `out` untouched: load it from the save as before.
  bool take(int slot, Pet& out);

  bool live(int slot) const { return valid(slot) && live_[slot]; }
  bool offScreen(int slot) const { return live(slot) && slot != active_; }   // the one "the herd runs it" test
  const Pet& at(int slot) const { return pets_[valid(slot) ? slot : 0]; }    // for the save, logs and tests

  // ---- world-clock inputs: each sits next to main's matching `pet.` call (D3) ----
  // Tick every off-screen pet by ms (main's <= 60 s steps). True when any off-screen pet's sick, away,
  // tucked or missed-bedtime flag differs from the last update() (or from its load/store), so flag
  // changes made by setNight / sendAllAway are reported too. Meter changes alone return false (D6).
  bool update(uint32_t ms);
  // Night flag; a wake edge is applied at once: if (p.takeWake()) p.morningAppetite().
  void setNight(bool night);
  void setSchool(int slot, bool inWindow);   // per slot: the hatch-day exemption is per animal
  void setRate(int slot, uint16_t q8);       // the slot's stage rate (Pet::setStageRateQ8)
  void setNap(bool nap);                     // the offline nap is the world's
  void sleepNow();                           // a boot inside the night
  void morningAppetite();                    // boot: a wake time lay in the gap (care::wakeBetween)
  void callHomeFromSchool();                 // only pets at school come home (never grandma's) (D4)
  int  sendAllAway();                        // holiday mode; returns how many went to grandma's
  void catchUp(uint32_t worldMs);            // boot catch-up (Pet::catchUp, floor 25), skips grandma's

  // True when any off-screen pet's badge is a Moon or a wish (the animals-button marker). Grandma's
  // and school never count. The active animal is never in the herd, so it never counts.
  bool othersNeedCare(bool nightWindow) const;

private:
  static bool valid(int slot) { return slot >= 0 && slot < MAX_SLOTS; }
  static uint8_t flagsOf(const Pet& p);

  Pet     pets_[MAX_SLOTS];
  bool    live_[MAX_SLOTS]  = {};
  uint8_t flags_[MAX_SLOTS] = {};   // sick/away/tucked/missed at the last update (or load/store)
  int     active_ = -1;
};

}  // namespace herd
