#pragma once
#include <stdint.h>

// The day's surprise (fresh-days-and-wardrobe D1, D4-D6; spec daily-surprises): a pure, seeded pick of
// one scene (a visitor or weather) and one idea per animal per grove day, fixed the first time the day
// is seen, plus the morning dream from the day before. Hardware-free (no Arduino/LVGL includes),
// native-tested (test/test_today). main passes plain numbers: the grove day (grove_save::today, never
// steps back), the registry slot, and masks of what may be picked (the biome's visitors and the ideas
// whose picture exists, the grove's unlocks); io/today_save keeps one TodayRec per slot.
namespace today {

// Scene kinds. The values are saved (TodayRec::scene, recent[]): append only, never renumber.
// 0 = none (a day not seen yet). Wet is one kind, resolved when shown: a snow day in the snow season
// with a known date, else rain (wetLooksLikeSnow), so rain and snow are never two "different" picks.
enum class Scene : uint8_t {
  None      = 0,
  Butterfly = 1,
  Ladybug   = 2,
  Snail     = 3,
  Bird      = 4,
  Hedgehog  = 5,
  Frog      = 6,
  Wet       = 7,
  Wind      = 8,
};
static constexpr uint8_t SCENE_MAX     = 8;      // the highest scene value
static constexpr uint8_t VISITOR_COUNT = 6;      // Butterfly..Frog = 1..6

// Visitor masks: bit (v - 1) for visitor v (Butterfly = bit 0 .. Frog = bit 5), as Biome::visitors.
static constexpr uint8_t ALL_VISITORS = 0x3F;
bool isVisitor(Scene s);
uint8_t visitorBit(Scene s);                     // 0 for a non-visitor

// Scene candidate masks: bit s for scene s (bit 0 unused). sceneMask(visitors) = those visitors + wet + wind.
uint16_t sceneBit(Scene s);
uint16_t sceneMask(uint8_t visitors, bool weatherToo = true);   // false: the forecast has the weather

// Wet shows as a snow day only in the snow season with a known date (without a clock the season is unknown).
bool wetLooksLikeSnow(bool seasonIsSnow, bool dateKnown);

// The weather a scene shows (D4, D7; daily-surprises "Weather"): wet resolves to Rain or Snow (wetLooksLikeSnow),
// wind is Wind, a visitor day (or none) has no weather. Not saved: resolved each time it is shown.
enum class Weather : uint8_t { None, Rain, Snow, Wind };
Weather weatherOf(Scene s, bool seasonIsSnow, bool dateKnown);
const char* weatherName(Weather w);              // log name (ASCII): "none", "rain", "snow", "wind"

// Ideas (D5). The values are saved (TodayRec::idea, the highlight): append only. 0 = none.
enum class Idea : uint8_t {
  None      = 0,
  Pond      = 1,
  Swing     = 2,
  Treehouse = 3,
  Book      = 4,
  Catch     = 5,
  Memory    = 6,
  Bath      = 7,
  Cuddle    = 8,
};
static constexpr uint8_t IDEA_MAX = 8;
// Idea masks: bit (i - 1) for idea i.
uint8_t ideaBit(Idea i);
// The ideas the pet can do now: book, Catch, Memory, bath and cuddle always, a visit only once that unlock
// shows. main ANDs this with the ideas whose picture exists (an idea without one is never picked).
uint8_t ideaMask(bool pond, bool swing, bool treehouse);

// The day's scene (D4). candidates = sceneMask(biome visitors with an icon) (bits outside 1..8 ignored);
// recent = the last three SEEN days' scenes, newest first (0 = none). Removes the last scene (recent[0])
// and every visitor in recent[0..2], then picks hash(day, slot) among what remains. If that empties the set
// (missing art), the visitor-gap rule is dropped first, then the last-scene rule; an empty candidate mask
// gives Wet. Always returns a scene (never None). Deterministic.
// visitorGap: how many of recent[] a visitor stays away: 3, or 2 while a forecast covers now (real-weather D8: then
// the candidates are visitors only, and with four of them a gap of three would leave one fixed round for ever).
Scene pickScene(uint16_t day, uint8_t slot, uint16_t candidates, const uint8_t recent[3], int visitorGap = 3);

// The day's idea (D5): hash(day, slot) among `allowed` (ideaMask & has-an-icon) without the previous idea.
// When that leaves nothing (a mask of only the previous idea, or empty), None: no idea that day (the spec's
// "never the same as its previous idea" wins; with art in place at least five ideas are always allowed).
Idea pickIdea(uint16_t day, uint8_t slot, uint8_t allowed, Idea previous);

// The care events that can make an idea come true (D5; story 6 calls todayNote at the care sites).
enum class CareEvent : uint8_t {
  VisitPond,        // a visit of that unlock (the pet went there)
  VisitSwing,
  VisitTreehouse,
  BookCounted,      // a counted book
  CatchGame,        // a Catch game with at least one catch
  MemoryGame,       // a Memory game with at least one pair
  BathFinished,     // a finished bath
  Cuddle,           // a cuddle of at least 3 beats
};
bool ideaMatches(Idea idea, CareEvent e);

// One animal's day (D1). POD, saved verbatim by io/today_save (an array of 8, one per registry slot).
// All zero = fresh: no day seen, nothing done. `scene != 0` marks the day as fixed (seen).
static constexpr uint8_t FLAG_MET  = 0x01;   // today's visitor was met
static constexpr uint8_t FLAG_DONE = 0x02;   // today's idea came true
static constexpr uint8_t FLAG_TOLD = 0x04;   // today's dream was told
struct TodayRec {
  uint16_t day;            // the grove day these fields belong to (0 = none yet)
  uint16_t prevDay;        // the day prevHighlight belongs to (0 = none)
  uint8_t  scene;          // Scene, fixed at the day's first look (0 = not yet)
  uint8_t  idea;           // Idea, fixed with the scene; between a roll-over and the fix: the last seen day's idea
  uint8_t  recent[3];      // the last three seen days' scenes, newest first (0 = none)
  uint8_t  flags;          // FLAG_*
  uint8_t  prevHighlight;  // the highlight of prevDay (highlightOf), for the morning dream
  uint8_t  pad;            // zero
};
static_assert(sizeof(TodayRec) == 12, "TodayRec is a saved layout (\"today\" NVS record)");

// Out-of-range scene / idea / recent values (a damaged record) back to none, flags to the known bits.
void sanitize(TodayRec& r);

// A day's highlight, one byte: low nibble = the idea that came true (0 none), high nibble = the visitor met
// (its Scene value 1..6, 0 none). dreamFor picks the idea first.
uint8_t highlightOf(const TodayRec& r);

// The day roll-over: only forward (day > r.day; a day at or below r.day is the open day, as grove's day
// that never steps back: a lazily saved clock can come back a little behind after a power cut). Moves the
// old day's highlight into prevHighlight / prevDay, pushes the old day's scene onto recent only if that day
// was seen, clears the flags and the scene. `idea` keeps the old day's idea until fix() picks the new one
// (the "never the previous idea" rule). Returns whether it rolled.
bool rollOver(TodayRec& r, uint16_t day);
// Fix the open day's scene and idea if not fixed yet (scene == 0). Returns whether it fixed them.
bool fix(TodayRec& r, uint8_t slot, uint16_t sceneCandidates, uint8_t ideasAllowed, int visitorGap = 3);
// The look at `day`: rollOver then fix. Returns whether the record changed (the caller saves it).
bool look(TodayRec& r, uint16_t day, uint8_t slot, uint16_t sceneCandidates, uint8_t ideasAllowed, int visitorGap = 3);

// The morning dream (D6): yesterday's idea if it came true, else the visitor met, else a daydream. A gap
// (prevDay is not today - 1, or none) gives a daydream. `what` is the Idea or Scene value (0 for a daydream).
enum class DreamKind : uint8_t { Daydream, Idea, Visitor };
struct Dream {
  DreamKind kind;
  uint8_t   what;
};
Dream dreamFor(uint8_t prevHighlight, uint16_t prevDay, uint16_t today);
// The open day still owes its dream (D6): the day is fixed (seen, so the roll-over moved yesterday's highlight in)
// and `day` (the grove day now) is still that day, and FLAG_TOLD is clear. Once a day: the flag is saved, so a
// restart tells nothing new; the next roll-over clears it. main adds the rest of the gate (the touch, the hatch
// day, the party, milestone, reveal and greeting ahead of it, a free bubble).
bool dreamOwed(const TodayRec& r, uint16_t day);

// Log names (ASCII, not UI text).
const char* sceneName(uint8_t scene);
const char* ideaName(uint8_t idea);

}  // namespace today
