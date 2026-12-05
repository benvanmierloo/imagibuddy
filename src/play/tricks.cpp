#include "tricks.h"

#include "../core/play.h"
#include "tuning.h"

namespace play {
namespace {

// A key holds from its t until the next key's t (no tweening: every pose change costs a redraw).
struct Key { uint16_t t; int16_t dx, dy, hdx, hdy; int8_t look; uint16_t flags; };

constexpr uint16_t E = POSE_EARS, T = POSE_TAIL, G = POSE_GRIN, S = POSE_SHUT, SP = POSE_SPARK;
constexpr uint16_t W = POSE_WINK, ST = POSE_STAR, O = POSE_O, TG = POSE_TONGUE;
constexpr uint16_t APEX = FLIP_UPSIDE_DOWN ? (POSE_UPSIDE | S | E) : (S | E);
constexpr int16_t APEX_HDY = FLIP_UPSIDE_DOWN ? 0 : 5;   // no turn: a tuck (head sunk into the body)

// Flip: crouch, stretch up on its toes (ears up), upside down in the air (eyes shut), land with a
// squash and a spark burst, settle with a grin. Whole-pet steps: the top and the landing (2): the
// crouch and the stretch move only the head (an upright "in the air" pose cost ~60 ms more and
// read no better than going straight over).
const Key FLIP[] = {
    {0, 0, 0, 0, 4, 0, 0},                          // crouch: the head sinks into the body
    {160, 0, 0, 0, -4, 0, E},                       // stretch: head up, ears up
    {280, 0, -10, 0, APEX_HDY, 0, APEX},            // the top: upside down, eyes shut (turned about
                                                    // its centre, so it stays clear of the top bar)
    {620, 0, 0, 0, 5, 0, SP},                       // land: squash + sparks
    {780, 0, 0, 0, 2, 0, G},                        // spring back
    {900, 0, 0, 0, 0, 0, G},                        // ta-da
    {(uint16_t)play_tune::TRICK_FLIP_MS, 0, 0, 0, 0, 0, 0}};

// Dance: the head bops left / down / right / down to a 200 ms beat with the eyes, ears and tail,
// grinning; a little jump with sparks to finish. Whole-pet steps: the jump and the landing (2).
const Key DANCE[] = {
    {0, 0, 0, -4, 0, -1, G | T},
    {200, 0, 0, 0, 3, 0, G | E},
    {400, 0, 0, 4, 0, 1, G | T},
    {600, 0, 0, 0, 3, 0, G | E},
    {800, 0, 0, -4, 0, -1, G | T},
    {1000, 0, 0, 0, 3, 0, G | E},
    {1200, 0, 0, 4, 0, 1, G | T},
    {1360, 0, -8, 0, -2, 0, G | E | SP},            // jump
    {1480, 0, 0, 0, 2, 0, G},                       // land
    {(uint16_t)play_tune::TRICK_DANCE_MS, 0, 0, 0, 0, 0, 0}};

// Wink (book trick): glance aside with the head tilted and a grin, shut the left eye, open it again,
// settle. Head and face only: no whole-pet steps.
const Key WINK[] = {
    {0, 0, 0, 2, 0, 1, G},                          // glance right, grinning
    {150, 0, 0, 4, 1, 1, G},                        // the head tilts
    {300, 0, 0, 4, 1, 1, G | W},                    // the wink
    {650, 0, 0, 4, 1, 1, G},                        // the eye opens again
    {800, 0, 0, 0, 0, 0, G},                        // back to the front, still grinning
    {(uint16_t)play_tune::TRICK_WINK_MS, 0, 0, 0, 0, 0, 0}};

// Bow: the head dips with the eyes shut, holds, rises with a grin and the ears up. No whole-pet steps.
const Key BOW[] = {
    {0, 0, 0, 0, 3, 0, S},                          // dipping
    {200, 0, 0, 0, 6, 0, S},                        // down, eyes shut
    {800, 0, 0, 0, 4, 0, S},                        // starting to rise
    {1000, 0, 0, 0, -3, 0, G | E},                  // up: grin, ears up
    {1200, 0, 0, 0, 0, 0, G},                       // settled
    {(uint16_t)play_tune::TRICK_BOW_MS, 0, 0, 0, 0, 0, 0}};

// Peekaboo: duck and hide (eyes shut), hold, pop up with star eyes, the "O" mouth, ears up and a
// spark, then settle with a grin. No whole-pet steps.
const Key PEEKABOO[] = {
    {0, 0, 0, 0, 4, 0, S},                          // ducking
    {150, 0, 0, 0, 6, 0, S},                        // hidden
    {750, 0, 0, 0, -4, 0, ST | O | E | SP},         // boo!
    {1000, 0, 0, 0, -2, 0, ST | O},                 // still amazed
    {1200, 0, 0, 0, 0, 0, G},                       // settled with a grin
    {(uint16_t)play_tune::TRICK_PEEKABOO_MS, 0, 0, 0, 0, 0, 0}};

// Wiggle: the head shakes +-5 every 150 ms, tongue out, eyes glancing with it, tail and ears
// flicking in turn. Head-only (a whole-pet wiggle would be 6-8 whole-pet steps).
const Key WIGGLE[] = {
    {0, 0, 0, -5, 0, -1, TG | T},
    {150, 0, 0, 5, 0, 1, TG | E},
    {300, 0, 0, -5, 0, -1, TG | T},
    {450, 0, 0, 5, 0, 1, TG | E},
    {600, 0, 0, -5, 0, -1, TG | T},
    {750, 0, 0, 5, 0, 1, TG | E},
    {900, 0, 0, -3, 0, -1, TG | T},
    {1050, 0, 0, 0, 0, 0, G},                       // tongue in, a grin
    {(uint16_t)play_tune::TRICK_WIGGLE_MS, 0, 0, 0, 0, 0, 0}};

// Big jump: crouch, leap -16 (twice the dance's jump) with star eyes and the ears up, land with a
// squash and sparks, spring back, grin. Whole-pet steps: the leap and the landing (2). The head is
// tucked into the shoulders (+6) while up, so its top rises no more than the dance's (-8 / -2) and
// clears the top bar on all six animals (sim look-check: with the head stretched, -16 and even the
// -14 fallback touched the bar on five of six; the giraffe has 9 px above its head at rest).
const Key JUMP[] = {
    {0, 0, 0, 0, 5, 0, 0},                          // crouch
    {250, 0, -16, 0, 6, 0, ST | E},                 // the leap, head tucked
    {600, 0, 0, 0, 5, 0, SP},                       // land: squash + sparks
    {760, 0, 0, 0, 2, 0, G},                        // spring back
    {900, 0, 0, 0, 0, 0, G},                        // ta-da
    {(uint16_t)play_tune::TRICK_JUMP_MS, 0, 0, 0, 0, 0, 0}};

// Hold the key at `t`; false once past the end key (out = identity).
bool run(const Key* k, size_t n, uint32_t t, TrickPose& o) {
  o = {0, 0, 0, 0, 0, 0, 0};
  if (t >= k[n - 1].t) return false;
  size_t i = 0;
  while (i + 2 < n && t >= k[i + 1].t) i++;
  const Key& a = k[i];
  o = {a.dx, a.dy, a.hdx, a.hdy, a.look, a.flags, (uint8_t)i};
  return true;
}

// One row per Trick, in enum order. The last key of each table is its end (t = its duration).
struct TrickDef { const Key* keys; size_t count; uint32_t durationMs; const char* name; };
template <size_t N>
constexpr TrickDef def(const Key (&k)[N], uint32_t ms, const char* name) { return {k, N, ms, name}; }
const TrickDef TRICKS[] = {
    def(FLIP, play_tune::TRICK_FLIP_MS, "flip"),
    def(DANCE, play_tune::TRICK_DANCE_MS, "dance"),
    def(WINK, play_tune::TRICK_WINK_MS, "wink"),
    def(BOW, play_tune::TRICK_BOW_MS, "bow"),
    def(PEEKABOO, play_tune::TRICK_PEEKABOO_MS, "peekaboo"),
    def(WIGGLE, play_tune::TRICK_WIGGLE_MS, "wiggle"),
    def(JUMP, play_tune::TRICK_JUMP_MS, "jump"),
};
static_assert(sizeof(TRICKS) / sizeof(TRICKS[0]) == TRICK_COUNT, "one TRICKS row per Trick");
static_assert(trickBit(Trick::Flip) == TRICK_FLIP && trickBit(Trick::Dance) == TRICK_DANCE &&
              trickBit(Trick::Wink) == TRICK_WINK && trickBit(Trick::Bow) == TRICK_BOW &&
              trickBit(Trick::Peekaboo) == TRICK_PEEKABOO && trickBit(Trick::Wiggle) == TRICK_WIGGLE &&
              trickBit(Trick::Jump) == TRICK_JUMP, "Trick order = the TRICK_* bit order");

const TrickDef* find(Trick t) { return (int)t < TRICK_COUNT ? &TRICKS[(int)t] : nullptr; }

}  // namespace

uint32_t trickDurationMs(Trick t) {
  const TrickDef* d = find(t);
  return d ? d->durationMs : 0;
}

const char* trickName(Trick t) {
  const TrickDef* d = find(t);
  return d ? d->name : "?";
}

bool trickPose(Trick t, uint32_t ms, TrickPose& out) {
  const TrickDef* d = find(t);
  if (!d) { out = {0, 0, 0, 0, 0, 0, 0}; return false; }
  return run(d->keys, d->count, ms, out);
}

// ---- grove visits (grove-and-rooms D11)
namespace {

// A visit key: q = how far toward the unlock, in quarters of the reach (whole-pet x); dy whole-pet y; the
// head and face as in a trick key. look +1 = toward the unlock (the sign of the reach), -1 = back.
struct VKey { uint16_t t; int8_t q, dy, hdx, hdy, look; uint16_t flags; };
constexpr uint16_t AR = POSE_ARRIVE;

// Over (shared): a crouch, then two hops of a quarter + a quarter each (air, land): 4 whole-pet keys.
#define VISIT_GO                                                                                         \
    {0, 0, 0, 0, 3, 1, 0},          /* crouch, looking toward the unlock */                              \
    {150, 1, -8, 0, -2, 1, E},      /* hop 1: in the air */                                              \
    {330, 2, 0, 0, 2, 1, 0},        /* land with a squash */                                             \
    {450, 3, -8, 0, -2, 1, E},      /* hop 2 */                                                          \
    {630, 4, 0, 0, 2, 1, 0}         /* there */
// Back (shared): the same two hops home (4 whole-pet keys), a settle with a grin, then the end key.
#define VISIT_BACK                                                                                       \
    {2250, 4, 0, 0, 3, -1, 0},      /* crouch, looking home */                                           \
    {2400, 3, -8, 0, -2, -1, T},                                                                         \
    {2580, 2, 0, 0, 2, -1, 0},                                                                           \
    {2700, 1, -8, 0, -2, -1, T},                                                                         \
    {2880, 0, 0, 0, 2, 0, 0},       /* home: exactly on its spot */                                      \
    {2980, 0, 0, 0, 0, 0, G},                                                                            \
    {(uint16_t)play_tune::VISIT_MS, 0, 0, 0, 0, 0, 0}

// Swing: the head sways with the seat (the swing's own sway is + for its first 400 ms, - for the next,
// ~0.8 s a swing), grinning, ear and tail flicks in turn. Head only. The eyes follow the swing (main).
const VKey SWING_V[] = {
    VISIT_GO,
    {750, 4, 0, 3, 0, 0, G | AR},
    {1150, 4, 0, -3, 0, 0, G | T},
    {1550, 4, 0, 3, 0, 0, G | E},
    {1950, 4, 0, -2, 0, 0, G | T},
    {2150, 4, 0, 0, 0, 0, G},
    VISIT_BACK};

// Pond: crouches to the water ("O"), splash (eyes shut; main bursts the droplets and ripples the pond),
// pops up delighted with the ears up, shakes its head with the tongue out, grins. Head only.
const VKey POND_V[] = {
    VISIT_GO,
    {750, 4, 0, 0, 5, 0, O | AR},
    {1000, 4, 0, 0, 6, 0, S},
    {1300, 4, 0, 0, -3, 0, G | E},
    {1500, 4, 0, -3, 0, 0, TG | T},
    {1650, 4, 0, 3, 0, 0, TG | E},
    {1800, 4, 0, -3, 0, 0, TG | T},
    {1950, 4, 0, 0, 0, 0, G},
    VISIT_BACK};

// Treehouse: stretches up to look at the hut (main points the eyes at it; its window lights up), then
// waves: the head rocks with an ear and a tail flick in turn, and a grin. Head only.
const VKey TREE_V[] = {
    VISIT_GO,
    {750, 4, 0, 0, -4, 0, AR},
    {950, 4, 0, -3, -4, 0, E},
    {1150, 4, 0, 3, -4, 0, T},
    {1350, 4, 0, -3, -4, 0, E},
    {1550, 4, 0, 3, -4, 0, T},
    {1750, 4, 0, 0, -2, 0, G},
    {2000, 4, 0, 0, 0, 0, G},
    VISIT_BACK};
#undef VISIT_GO
#undef VISIT_BACK

struct VisitDef { const VKey* keys; size_t count; const char* name; };
template <size_t N>
constexpr VisitDef vdef(const VKey (&k)[N], const char* name) { return {k, N, name}; }
const VisitDef VISITS[] = {vdef(SWING_V, "swing"), vdef(POND_V, "pond"), vdef(TREE_V, "treehouse")};
static_assert(sizeof(VISITS) / sizeof(VISITS[0]) == VISIT_COUNT, "one VISITS row per Visit");

const VisitDef* findVisit(Visit v) { return (int)v < VISIT_COUNT ? &VISITS[(int)v] : nullptr; }

}  // namespace

uint32_t visitDurationMs(Visit v) {
  const VisitDef* d = findVisit(v);
  return d ? d->keys[d->count - 1].t : 0;
}

const char* visitName(Visit v) {
  const VisitDef* d = findVisit(v);
  return d ? d->name : "?";
}

bool visitPose(Visit v, int reach, uint32_t ms, TrickPose& o) {
  o = {0, 0, 0, 0, 0, 0, 0};
  const VisitDef* d = findVisit(v);
  if (!d || ms >= d->keys[d->count - 1].t) return false;
  size_t i = 0;
  while (i + 2 < d->count && ms >= d->keys[i + 1].t) i++;
  const VKey& k = d->keys[i];
  const int dir = reach < 0 ? -1 : 1;
  o = {(int16_t)(reach * k.q / 4), k.dy, k.hdx, k.hdy, (int8_t)(k.look * dir), k.flags, (uint8_t)i};
  return true;
}

int visitReach(int petX, int petW, int anchorX, int scrW, int cap) {
  int r = (anchorX - (petX + petW / 2)) / 2;
  if (cap < 0) cap = 0;
  if (r > cap) r = cap;
  if (r < -cap) r = -cap;
  const int lo = play_tune::VISIT_EDGE_PX - petX;                      // the left edge stays on screen
  const int hi = scrW - play_tune::VISIT_EDGE_PX - (petX + petW);      // ... and the right one
  if (lo > hi) return 0;                                               // a box wider than the screen: stay put
  if (r < lo) r = lo > 0 ? 0 : lo;
  if (r > hi) r = hi < 0 ? 0 : hi;
  return r;
}

bool pickTrick(uint8_t learned, uint32_t r, Trick& out) {
  Trick known[TRICK_COUNT];
  int n = 0;
  for (int i = 0; i < TRICK_COUNT; i++)
    if (learned & trickBit((Trick)i)) known[n++] = (Trick)i;
  if (!n) return false;
  out = known[(r >> 8) % n];
  return true;
}

}  // namespace play
