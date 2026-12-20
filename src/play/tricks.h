#pragma once
// Tricks (play-and-games D9): keyframe tables for a whole-pet motion overlay. Pure data and
// maths (no LVGL, no Arduino), native-tested; the rig applies the pose per part (PetRig::setMotion).
//
// Cheap to render on the board (no PSRAM, software LVGL): a pose is HELD until the next key (no
// tweening), every move is whole pixels, and there is no per-part scale or rotation, so the pet's
// images stay plain blits. Each change of pose redraws what it uncovers, so the tables are a
// budget: moving the whole pet (dx/dy) redraws the pet's whole box (~55-65 ms on the board under
// the snow decor), moving the head group redraws only the head (~half). A flip has a few whole-pet
// steps; the dance is head / ears / tail / eyes with one whole-pet beat at the end; wink, bow,
// peekaboo and wiggle never move the whole pet (head and face only); the big jump has two.
#include <stddef.h>
#include <stdint.h>

namespace play {

// A trick's bit in the learned mask (core/play.h TRICK_*) is 1 << (int)Trick. New tricks are
// appended before Count (with their bit and a table row in tricks.cpp); never renumber.
enum class Trick : uint8_t { Flip = 0, Dance = 1, Wink = 2, Bow = 3, Peekaboo = 4, Wiggle = 5, Jump = 6, Count };
constexpr int TRICK_COUNT = (int)Trick::Count;
constexpr uint8_t trickBit(Trick t) { return (uint8_t)(1u << (int)t); }
constexpr uint8_t ALL_TRICKS = (uint8_t)((1u << TRICK_COUNT) - 1);   // every known trick's bit

// TrickPose::flags
enum : uint16_t {
  POSE_EARS   = 1,    // ears / crest at their tic offset (no ears: nothing)
  POSE_TAIL   = 2,    // the tail flick (no tail: nothing)
  POSE_GRIN   = 4,    // the grin for the smile
  POSE_SHUT   = 8,    // eyes squeezed shut (the closed arcs; sets without them keep their eyes)
  POSE_UPSIDE = 16,   // drawn upside down (the one rotated pose of the flip, FLIP_UPSIDE_DOWN)
  POSE_SPARK  = 32,   // cue: a spark burst at the head as this key starts (once per key)
  POSE_WINK   = 64,   // the left eye shut (R_CLOSED_L), the right one as it is
  POSE_STAR   = 128,  // star eyes (R_EYES_STAR_L/R)
  POSE_O      = 256,  // the "O" mouth (R_MOUTH_O)
  POSE_TONGUE = 512,  // the tongue out (R_MOUTH_TONGUE)
  POSE_ARRIVE = 1024, // cue (visits): the pet is at the unlock and its play starts; main makes the unlock react
                      // (and the pond splash), once per key
};
// Face cues the set lacks the part for are skipped (the rig's precedence: eyes shut > wink > star,
// mouth tongue > O > grin, each over the expression's).

// One instant of a trick. dx/dy: whole-pet offset in screen px (negative dy = up). headDx/headDy:
// the head and everything on it, in grown-up px (the rig scales them for a baby); +headDy sinks
// the head into the body (a squash), -headDy stretches. look: the eyes glance -1 left, 1 right.
struct TrickPose {
  int16_t dx, dy, headDx, headDy;
  int8_t look;
  uint16_t flags;
  uint8_t key;   // index of the key this pose comes from (a new key = a pose change)
};

// The flip's apex pose is drawn upside down (a 180 degree turn of each part about the pet's
// centre, nearest-neighbour). It is the trick's one transformed frame: the pose holds still while
// it shows (breathing frozen, eyes shut) so it renders once. False: the apex is a tuck (head sunk,
// eyes shut) instead.
constexpr bool FLIP_UPSIDE_DOWN = true;

uint32_t trickDurationMs(Trick t);
const char* trickName(Trick t);   // "flip", "dance", "wink", ... (serial logs)
// Pose at `t_ms` after the start. Returns false once the trick is over (out = identity).
bool trickPose(Trick t, uint32_t t_ms, TrickPose& out);
// A learned-trick bitmask (core/play.h TRICK_*) -> a random known trick; false if none known.
// `r` is any random number.
bool pickTrick(uint8_t learned, uint32_t r, Trick& out);

// Grove visits (grove-and-rooms D11): the same held-pose overlay as a trick. The pet hops `reach` px
// toward the unlock in two whole-pixel hops (air, land), plays there with head, ear, tail and face keys
// only (a whole-pet key redraws the pet's whole box), and hops back; the last key is identity, so the
// pet ends exactly on its spot. The play starts with a POSE_ARRIVE key. look +1 = toward the unlock.
// The day's visitor (visitors-stay-and-play D2) uses the same machinery: its six kinds follow the order of
// today::Visitor (Butterfly..Frog), each a table of the pet's half of the moment in the play window
// (750..2250 ms): head and face keys only, except the bird's three small in-place hops (whole-pet dy keys).
enum class Visit : uint8_t {
  Swing = 0, Pond = 1, Treehouse = 2,
  Butterfly = 3, Ladybug = 4, Snail = 5, Bird = 6, Hedgehog = 7, Frog = 8,
  Count
};
constexpr int VISIT_COUNT = (int)Visit::Count;
uint32_t visitDurationMs(Visit v);
const char* visitName(Visit v);   // "swing", "pond", "treehouse", "butterfly", "ladybug", "snail", "bird", "hedgehog", "frog"
// Pose at `t_ms` after the start, for a visit that goes `reach` px (negative = to the left). False once
// over (out = identity).
bool visitPose(Visit v, int reach, uint32_t t_ms, TrickPose& out);
// How far a visit goes: half the way from the pet's centre to the unlock's x, at most `cap` px, and never so
// far that the pet's box (petX, petW) leaves the screen (VISIT_EDGE_PX inside it).
int visitReach(int petX, int petW, int anchorX, int scrW, int cap);

}  // namespace play
