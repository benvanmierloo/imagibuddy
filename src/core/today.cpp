#include "today.h"

namespace today {

namespace {

// A fixed-width integer mix (the murmur3 finalizer): the same inputs give the same pick on every build.
uint32_t mix(uint32_t h) {
  h ^= h >> 16;
  h *= 0x85EBCA6BUL;
  h ^= h >> 13;
  h *= 0xC2B2AE35UL;
  h ^= h >> 16;
  return h;
}

// The scene and the idea use their own salt, so they don't move in lockstep.
const uint32_t SALT_SCENE = 0x5CE7E5A1UL;
const uint32_t SALT_IDEA  = 0x1DEA7B0BUL;

uint32_t hash(uint16_t day, uint8_t slot, uint32_t salt) {
  return mix(((uint32_t)day << 8 | slot) ^ salt);
}

int popcount(uint32_t m) {
  int n = 0;
  for (; m; m &= m - 1) n++;
  return n;
}

// The index of the n-th set bit of m (n < popcount(m)).
int nthBit(uint32_t m, int n) {
  for (int b = 0; b < 32; b++)
    if (m & (1UL << b)) {
      if (n == 0) return b;
      n--;
    }
  return -1;
}

const uint16_t SCENE_VALID = 0x1FE;   // bits 1..8

}  // namespace

bool isVisitor(Scene s) { return (uint8_t)s >= 1 && (uint8_t)s <= VISITOR_COUNT; }

uint8_t visitorBit(Scene s) { return isVisitor(s) ? (uint8_t)(1u << ((uint8_t)s - 1)) : 0; }

uint16_t sceneBit(Scene s) {
  const uint8_t v = (uint8_t)s;
  return (v >= 1 && v <= SCENE_MAX) ? (uint16_t)(1u << v) : 0;
}

uint16_t sceneMask(uint8_t visitors, bool weatherToo) {
  return (uint16_t)(((visitors & ALL_VISITORS) << 1) | (weatherToo ? sceneBit(Scene::Wet) | sceneBit(Scene::Wind) : 0));
}

bool wetLooksLikeSnow(bool seasonIsSnow, bool dateKnown) { return seasonIsSnow && dateKnown; }

Weather weatherOf(Scene s, bool seasonIsSnow, bool dateKnown) {
  if (s == Scene::Wet) return wetLooksLikeSnow(seasonIsSnow, dateKnown) ? Weather::Snow : Weather::Rain;
  return s == Scene::Wind ? Weather::Wind : Weather::None;
}

const char* weatherName(Weather w) {
  switch (w) {
    case Weather::Rain: return "rain";
    case Weather::Snow: return "snow";
    case Weather::Wind: return "wind";
    default:            return "none";
  }
}

uint8_t ideaBit(Idea i) {
  const uint8_t v = (uint8_t)i;
  return (v >= 1 && v <= IDEA_MAX) ? (uint8_t)(1u << (v - 1)) : 0;
}

uint8_t ideaMask(bool pond, bool swing, bool treehouse) {
  uint8_t m = ideaBit(Idea::Book) | ideaBit(Idea::Catch) | ideaBit(Idea::Memory) | ideaBit(Idea::Bath) |
              ideaBit(Idea::Cuddle);
  if (pond) m |= ideaBit(Idea::Pond);
  if (swing) m |= ideaBit(Idea::Swing);
  if (treehouse) m |= ideaBit(Idea::Treehouse);
  return m;
}

Scene pickScene(uint16_t day, uint8_t slot, uint16_t candidates, const uint8_t recent[3], int visitorGap) {
  uint16_t all = candidates & SCENE_VALID;
  if (!all) return Scene::Wet;                               // no candidate at all: still a scene
  const uint16_t last = sceneBit((Scene)recent[0]);
  uint16_t gap = 0;                                          // visitors seen in the last three seen days
  for (int i = 0; i < visitorGap; i++)
    if (isVisitor((Scene)recent[i])) gap |= sceneBit((Scene)recent[i]);
  uint16_t m = all & ~last & ~gap;
  if (!m) m = all & ~last;                                   // missing art: drop the visitor gap first
  if (!m) m = all;                                           // then the last-scene rule
  const int n = popcount(m);
  return (Scene)nthBit(m, (int)(hash(day, slot, SALT_SCENE) % (uint32_t)n));
}

Idea pickIdea(uint16_t day, uint8_t slot, uint8_t allowed, Idea previous) {
  const uint8_t m = allowed & (uint8_t)~ideaBit(previous);
  if (!m) return Idea::None;
  const int n = popcount(m);
  return (Idea)(nthBit(m, (int)(hash(day, slot, SALT_IDEA) % (uint32_t)n)) + 1);
}

bool ideaMatches(Idea idea, CareEvent e) {
  switch (e) {
    case CareEvent::VisitPond:      return idea == Idea::Pond;
    case CareEvent::VisitSwing:     return idea == Idea::Swing;
    case CareEvent::VisitTreehouse: return idea == Idea::Treehouse;
    case CareEvent::BookCounted:    return idea == Idea::Book;
    case CareEvent::CatchGame:      return idea == Idea::Catch;
    case CareEvent::MemoryGame:     return idea == Idea::Memory;
    case CareEvent::BathFinished:   return idea == Idea::Bath;
    case CareEvent::Cuddle:         return idea == Idea::Cuddle;
  }
  return false;
}

void sanitize(TodayRec& r) {
  if (r.scene > SCENE_MAX) r.scene = 0;
  if (r.idea > IDEA_MAX) r.idea = 0;
  for (int i = 0; i < 3; i++)
    if (r.recent[i] > SCENE_MAX) r.recent[i] = 0;
  r.flags &= FLAG_MET | FLAG_DONE | FLAG_TOLD;
  if ((r.prevHighlight & 0x0F) > IDEA_MAX || (r.prevHighlight >> 4) > VISITOR_COUNT) r.prevHighlight = 0;
  r.pad = 0;
}

uint8_t highlightOf(const TodayRec& r) {
  uint8_t h = 0;
  if ((r.flags & FLAG_DONE) && r.idea >= 1 && r.idea <= IDEA_MAX) h |= r.idea;
  if ((r.flags & FLAG_MET) && isVisitor((Scene)r.scene)) h |= (uint8_t)(r.scene << 4);
  return h;
}

bool rollOver(TodayRec& r, uint16_t day) {
  if (day <= r.day) return false;                            // the open day (never steps back)
  r.prevHighlight = highlightOf(r);
  r.prevDay       = r.day;
  if (r.scene) {                                             // only a seen day counts as history
    r.recent[2] = r.recent[1];
    r.recent[1] = r.recent[0];
    r.recent[0] = r.scene;
  }
  r.day   = day;
  r.scene = 0;
  r.flags = 0;
  r.pad   = 0;
  // r.idea: kept until fix() (the previous idea is not picked again)
  return true;
}

bool fix(TodayRec& r, uint8_t slot, uint16_t sceneCandidates, uint8_t ideasAllowed, int visitorGap) {
  if (r.scene) return false;
  r.scene = (uint8_t)pickScene(r.day, slot, sceneCandidates, r.recent, visitorGap);
  r.idea  = (uint8_t)pickIdea(r.day, slot, ideasAllowed, (Idea)r.idea);
  return true;
}

bool look(TodayRec& r, uint16_t day, uint8_t slot, uint16_t sceneCandidates, uint8_t ideasAllowed, int visitorGap) {
  const bool rolled = rollOver(r, day);
  const bool fixed  = fix(r, slot, sceneCandidates, ideasAllowed, visitorGap);
  return rolled || fixed;
}

Dream dreamFor(uint8_t prevHighlight, uint16_t prevDay, uint16_t today) {
  const Dream daydream = {DreamKind::Daydream, 0};
  if (!prevDay || (uint32_t)prevDay + 1 != today) return daydream;   // a gap, or no day before
  const uint8_t idea    = prevHighlight & 0x0F;
  const uint8_t visitor = prevHighlight >> 4;
  if (idea >= 1 && idea <= IDEA_MAX) return {DreamKind::Idea, idea};
  if (isVisitor((Scene)visitor)) return {DreamKind::Visitor, visitor};
  return daydream;
}

bool dreamOwed(const TodayRec& r, uint16_t day) {
  return r.scene && day <= r.day && !(r.flags & FLAG_TOLD);
}

const char* sceneName(uint8_t scene) {
  static const char* const N[SCENE_MAX + 1] = {"none", "butterfly", "ladybug", "snail", "bird",
                                               "hedgehog", "frog", "wet", "wind"};
  return scene <= SCENE_MAX ? N[scene] : "?";
}

const char* ideaName(uint8_t idea) {
  static const char* const N[IDEA_MAX + 1] = {"none", "pond", "swing", "treehouse", "book",
                                              "catch", "memory", "bath", "cuddle"};
  return idea <= IDEA_MAX ? N[idea] : "?";
}

}  // namespace today
