#include "herd.h"

namespace herd {

Badge badge(const Pet& p, bool hatched, bool nightWindow) {
  if (!hatched) return Badge::None;
  switch (p.presence()) {
    case Presence::Grandma: return Badge::House;
    case Presence::School:  return Badge::None;
    case Presence::Home:    break;
  }
  if (nightWindow) return p.tucked() ? Badge::None : Badge::Moon;
  switch (p.wish()) {
    case Wish::Food:     return Badge::Food;
    case Wish::Drink:    return Badge::Drink;
    case Wish::Play:     return Badge::Play;
    case Wish::Clean:    return Badge::Clean;
    case Wish::Medicine: return Badge::Medicine;
    case Wish::None:     break;
  }
  return Badge::None;
}

uint8_t Herd::flagsOf(const Pet& p) {
  const CareState s = p.state();
  return (uint8_t)((s.sick ? 1 : 0) | (s.away ? 2 : 0) | (s.tucked ? 4 : 0) | (s.missedBedtime ? 8 : 0));
}

void Herd::load(int slot, const CareState& s, bool hatched) {
  if (!valid(slot) || slot == active_) return;
  pets_[slot] = Pet();
  pets_[slot].restore(s);
  pets_[slot].setShown(false);
  live_[slot]  = hatched;
  flags_[slot] = flagsOf(pets_[slot]);
}

void Herd::store(int slot, const Pet& p, bool hatched) {
  if (!valid(slot)) return;
  pets_[slot] = p;
  pets_[slot].setShown(false);
  pets_[slot].setStageNap(false);
  live_[slot]  = hatched;
  flags_[slot] = flagsOf(pets_[slot]);
  if (slot == active_) active_ = -1;
}

bool Herd::take(int slot, Pet& out) {
  if (!valid(slot)) return false;
  active_ = slot;
  if (!live_[slot]) return false;
  live_[slot] = false;
  out = pets_[slot];
  out.setShown(true);
  return true;
}

bool Herd::update(uint32_t ms) {
  bool changed = false;
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (!offScreen(i)) continue;
    pets_[i].update(ms);
    const uint8_t f = flagsOf(pets_[i]);
    if (f != flags_[i]) { flags_[i] = f; changed = true; }
  }
  return changed;
}

void Herd::setNight(bool night) {
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (!offScreen(i)) continue;
    Pet& p = pets_[i];
    p.setNight(night);
    if (p.takeWake()) p.morningAppetite();   // every live pet is hatched
  }
}

void Herd::setSchool(int slot, bool inWindow) { if (offScreen(slot)) pets_[slot].setSchool(inWindow); }
void Herd::setRate(int slot, uint16_t q8)     { if (offScreen(slot)) pets_[slot].setStageRateQ8(q8); }

void Herd::setNap(bool nap) {
  for (int i = 0; i < MAX_SLOTS; i++) if (offScreen(i)) pets_[i].setNap(nap);
}

void Herd::sleepNow() {
  for (int i = 0; i < MAX_SLOTS; i++) if (offScreen(i)) pets_[i].sleepNow();
}

void Herd::morningAppetite() {
  for (int i = 0; i < MAX_SLOTS; i++) if (offScreen(i)) pets_[i].morningAppetite();   // no-op at grandma's
}

void Herd::callHomeFromSchool() {
  for (int i = 0; i < MAX_SLOTS; i++)   // callHome() on an away pet would bring it home from grandma's
    if (offScreen(i) && pets_[i].presence() == Presence::School) pets_[i].callHome();
}

int Herd::sendAllAway() {
  int n = 0;
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (!offScreen(i) || pets_[i].presence() == Presence::Grandma) continue;   // already there: untouched, not counted
    CareState c = pets_[i].state();
    c.away = true;
    pets_[i].restore(c);
    n++;
  }
  return n;
}

void Herd::catchUp(uint32_t worldMs) {
  for (int i = 0; i < MAX_SLOTS; i++)
    if (offScreen(i) && pets_[i].presence() != Presence::Grandma) pets_[i].catchUp(worldMs);
}

bool Herd::othersNeedCare(bool nightWindow) const {
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (!offScreen(i)) continue;
    const Badge b = badge(pets_[i], true, nightWindow);
    if (b != Badge::None && b != Badge::House) return true;
  }
  return false;
}

}  // namespace herd
