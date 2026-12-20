#include "visitor.h"
#include "grove.h"
#include "icons.h"
#include "../core/critter.h"
#include "../ui.h"
#include <stdio.h>

// See visitor.h. Two lv_images (the critter-layer one and the front twin), no custom draw (LVGL culls and blends the
// icon), only one shown: the shown one moved with lv_obj_set_pos only on a whole-pixel change, its source swapped only
// on a frame change, so at most one small invalidated area a step (a swap: the two boxes, once).
namespace visitor_view {
namespace {

using today::Scene;

// Wander -> (tap) Move -> Wander; Wander / Move / Rejoin -> (startMoment) Meet -> (MEET_BACK_MS, or endMoment when cut short) Rejoin -> Wander;
// Wander / Move -> (bye) Bye -> Leave -> Gone (from Meet / Rejoin: the rejoin first, then Bye; s_byeAfter).
// Meet and Rejoin show the twin, every other phase the critter-layer image.
enum class Phase : uint8_t { Wander, Move, Meet, Rejoin, Bye, Leave, Gone };   // Bye = the goodbye's move, then Leave

const lv_image_dsc_t* const ICON[today::VISITOR_COUNT][2] = {   // index = Scene value - 1; frame 1 null = frame 0
  {&icon_visitor_butterfly, &icon_visitor_butterfly_up},
  {&icon_visitor_ladybug,   &icon_visitor_ladybug_r},
  {&icon_visitor_snail,     &icon_visitor_snail_r},
  {&icon_visitor_bird,      &icon_visitor_bird_r},
  {&icon_visitor_hedgehog,  &icon_visitor_hedgehog_r},
  {&icon_visitor_frog,      nullptr},
};
const int PAD = 8;   // the press area reaches this far around the box (a small critter, a child's finger)
// The moment's step (meet and rejoin). 100 ms like the wander (architecture §6 rule 11); design Risks: the device
// check (4.1) may try 50 for the frog's leap while the pet's box redraws anyway.
const uint32_t MOMENT_STEP_MS = critter::STEP_MS;
// A moment main never ended (it always does, in visitEnded, at VISIT_MS or cut short): it rejoins on its own.

lv_obj_t*      s_img = nullptr;          // in the Grove tile's critter layer, behind the pet
lv_obj_t*      s_front = nullptr;        // the twin, on the overlay in front of the pet (Meet and Rejoin)
bool           s_useFront = false;       // the twin is the one placed and shown
Scene          s_kind = Scene::None;
Phase          s_phase = Phase::Gone;
bool           s_byeAfter = false;       // bye() during a moment or its rejoin: the goodbye starts when the rejoin is over
uint32_t       s_t0 = 0;                 // the move's, the moment's, the rejoin's, the goodbye's or the leave's start
uint32_t       s_now = 0;                // the last tick's (or the moment's start) time: endMoment's and groveShown's clock
uint32_t       s_lag = 0;                // the time spent in moves and moments: it wanders on from where they began, not where its path is now
critter::Pose  s_from = {0, 0, 0};       // where the move, the moment, the rejoin, the goodbye or the leave set off
critter::Pose  s_pose = {0, 0, 0};       // the last placed pose (whichever image)
critter::Anchor s_anchor = {};           // the pet for the moment (main, at the tap)
const void*    s_src[2] = {nullptr, nullptr};   // per image: [0] the critter layer's, [1] the twin's
bool           s_scenery = true;
bool           s_shown = false;          // the visitor is on screen, on the critter-layer image or the twin
bool           s_imgOn = false, s_frontOn = false;   // each image's hidden flag, as last set

int idx(Scene k) { return (int)k - 1; }
lv_obj_t* active() { return s_useFront ? s_front : s_img; }

void place(const critter::Pose& p) {
  lv_obj_t* o = active();
  const void*& cached = s_src[s_useFront ? 1 : 0];
  const lv_image_dsc_t* src = icon(s_kind, p.frame);
  if (src != cached) { lv_image_set_src(o, src); cached = src; }
  if (lv_obj_get_x(o) != p.x || lv_obj_get_y(o) != p.y) lv_obj_set_pos(o, p.x, p.y);
  s_pose = p;
}

// The two hidden flags from (s_shown, s_useFront): at most one image is ever shown (hide first, then show).
void apply() {
  const bool img = s_shown && !s_useFront;
  const bool front = s_shown && s_useFront && s_front;
  if (!img && s_imgOn) { s_imgOn = false; lv_obj_set_hidden(s_img, true); }
  if (s_front && !front && s_frontOn) { s_frontOn = false; lv_obj_set_hidden(s_front, true); }
  if (img && !s_imgOn) { s_imgOn = true; lv_obj_set_hidden(s_img, false); }
  if (front && !s_frontOn) { s_frontOn = true; lv_obj_set_hidden(s_front, false); }
}

void setShown(bool on) {
  if (on == s_shown) return;
  s_shown = on;
  apply();
}

// Swap which image carries the visitor: the new one gets the picture and the place first, then the flags flip.
void useFront(bool on) {
  if (on && !s_front) return;
  if (on == s_useFront) return;
  s_useFront = on;
  if (today::isVisitor(s_kind)) place(s_pose);
  apply();
}

// Its wander pose now: the loop clock less the time it spent in moves and moments (they end where they began, and
// the path goes on from there: no jump).
critter::Pose wandering(uint32_t now) { return critter::wander(s_kind, now - s_lag, horizonY()); }

uint32_t since(uint32_t now, uint32_t t0) { return (int32_t)(now - t0) > 0 ? now - t0 : 0; }

// The rejoin is over (or skipped): back on its wander path on the critter-layer image, or its goodbye starts there.
void backToWander(uint32_t now) {
  if (s_phase == Phase::Meet) s_lag += since(now, s_t0);    // (skipped: the moment's time too)
  s_phase = Phase::Wander;
  s_pose = wandering(now);
  if (s_byeAfter) {                                          // its goodbye, from its lane (critter::move keeps to it)
    s_byeAfter = false;
    s_phase = Phase::Bye;
    s_from = s_pose;
    s_t0 = now;
  }
  useFront(false);
}

}  // namespace

void build(lv_obj_t* tile) {
  s_img = lv_image_create(tile);
  lv_obj_set_scrollable(s_img, false);
  lv_obj_set_hidden(s_img, true);
  grove_view::tapTarget(s_img, grove_view::TAP_VISITOR, PAD);
  for (int v = 1; v <= today::VISITOR_COUNT; v++) {   // the path's box must be the picture's (tools/ui_icons.py)
    const critter::Size s = critter::sizeOf((Scene)v);
    for (int f = 0; f < 2; f++) {
      const lv_image_dsc_t* d = ICON[v - 1][f];
      if (d && (d->header.w != s.w || d->header.h != s.h))
        printf("[today] visitor %s frame %d is %dx%d, its path expects %dx%d\n", today::sceneName((uint8_t)v), f,
               (int)d->header.w, (int)d->header.h, s.w, s.h);
    }
  }
}

const lv_image_dsc_t* icon(Scene k, int frame) {
  if (!today::isVisitor(k)) return nullptr;
  const lv_image_dsc_t* d = ICON[idx(k)][frame ? 1 : 0];
  return d ? d : ICON[idx(k)][0];
}

bool hasIcon(Scene k) { return icon(k, 0) != nullptr; }

void buildFront(lv_obj_t* overlay) {
  s_front = lv_image_create(overlay);
  lv_obj_set_scrollable(s_front, false);
  lv_obj_set_clickable(s_front, false);          // a press goes on to the pet (pethit) or the Grove behind (hits())
  lv_obj_set_hidden(s_front, true);
}

void want(Scene k) {
  if (!s_img) return;
  if (!today::isVisitor(k) || !hasIcon(k)) k = Scene::None;
  if (leaving()) return;                                      // it finishes its goodbye and leaves first, whatever is wanted
  if (k == Scene::None) {
    s_kind = Scene::None;
    s_phase = Phase::Gone;
    s_useFront = false;                                       // (no twin left anywhere: a hide mid-moment, design Risks)
    s_shown = false;
    apply();
    return;
  }
  if (k == s_kind && s_phase != Phase::Gone) return;         // the same visitor: wandering, moving, playing or rejoining
  s_useFront = false;                                         // another kind: hidden until its first tick places it
  s_shown = false;
  apply();
  s_kind = k;
  s_phase = Phase::Wander;
  s_lag = 0;
  s_src[0] = s_src[1] = nullptr;                              // its picture at the next tick
}

bool tap(uint32_t now) {
  if (!s_shown || (s_phase != Phase::Wander && s_phase != Phase::Move)) return false;
  if (s_phase == Phase::Move) {                              // tapped again mid-move: start it again from where the first began
    s_lag += since(now, s_t0);
  } else {
    s_from = s_pose;
  }
  s_t0 = now;
  s_phase = Phase::Move;
  printf("[today] visitor %s: its move at %d,%d\n", today::sceneName((uint8_t)s_kind), s_pose.x, s_pose.y);
  return true;
}

bool bye(uint32_t now) {
  if (!s_shown || s_byeAfter) return false;
  if (s_phase == Phase::Meet || s_phase == Phase::Rejoin) {   // the moment ends first; the goodbye after its rejoin
    endMoment();
    s_byeAfter = true;
    return true;
  }
  if (s_phase != Phase::Wander && s_phase != Phase::Move) return false;
  if (s_phase == Phase::Wander) s_from = s_pose;             // (from a move in progress it starts again from where that began)
  s_t0 = now;
  s_phase = Phase::Bye;
  return true;
}

bool leaving() { return s_byeAfter || s_phase == Phase::Bye || s_phase == Phase::Leave; }

bool startMoment(Scene kind, const critter::Anchor& a, uint32_t now) {
  if (!s_img || !s_front || !s_shown || kind != s_kind || s_byeAfter) return false;
  if (s_phase != Phase::Wander && s_phase != Phase::Move && s_phase != Phase::Rejoin) return false;
  if (s_phase == Phase::Move) s_lag += since(now, s_t0);    // the move's time so far (the wander waits from where it began)
  s_from = s_pose;                                           // where it is now, mid-move or mid-rejoin too
  s_anchor = a;
  s_t0 = now;
  s_now = now;
  s_phase = Phase::Meet;
  useFront(true);
  const critter::Pose spot = critter::meetSpot(kind, s_from, a, horizonY());
  printf("[today] visitor %s moment: from %d,%d to its spot %d,%d (twin on; pet x %d-%d, head %d,%d half %d%s, body %d,%d-%d,%d%s)\n",
         today::sceneName((uint8_t)kind), s_from.x, s_from.y, spot.x, spot.y, a.petX0, a.petX1, a.headX, a.headY, a.headHalfW,
         a.head ? "" : ", guessed", a.bodyX0, a.bodyY0, a.bodyX1, a.bodyY1, a.body ? "" : ", guessed");
  return true;
}

bool endMoment() {
  if (s_phase != Phase::Meet) return false;
  const uint32_t t1 = (int32_t)(s_now - s_t0) > 0 ? s_now : s_t0;   // the last placed pose's time
  s_lag += t1 - s_t0;                                        // the moment's time: its path goes on from where it set off
  s_from = s_pose;                                           // the hold, or wherever a cut-short moment left it
  s_t0 = t1;
  s_phase = Phase::Rejoin;                                   // (still on the twin: it may cover the pet now)
  return true;
}

bool inMoment() { return s_phase == Phase::Meet; }

void groveShown(bool on) {
  if (on || !s_img) return;
  if (s_phase == Phase::Meet || s_phase == Phase::Rejoin) {   // the twin would stay on the overlay in the next room
    backToWander(s_now);
    printf("[today] visitor %s: left the Grove mid-moment, twin off\n", today::sceneName((uint8_t)s_kind));
  }
}

void tick(uint32_t now) {
  if (!s_img) return;
  s_now = now;
  if (s_phase == Phase::Gone || !s_scenery) { setShown(false); return; }
  uint32_t dt = since(now, s_t0);   // (the scenery clock is read a little earlier)
  if (s_phase == Phase::Move && dt >= critter::MOVE_MS) { s_lag += dt; s_phase = Phase::Wander; }   // the move is over: it wanders on from where it began
  if (s_phase == Phase::Meet && dt >= critter::MEET_BACK_MS) {   // the pet's back hops start: it goes back to its wander
    s_now = s_t0 + critter::MEET_BACK_MS;                          // as the pet hops home, from its hold (D3), not left
    s_pose = critter::meet(s_kind, critter::MEET_BACK_MS, s_from, s_anchor, horizonY(), MOMENT_STEP_MS);   // hanging there
    endMoment();
    s_now = now;
    dt = since(now, s_t0);
  }
  if (s_phase == Phase::Rejoin && dt >= critter::REJOIN_MS) {   // on its path again, in its lane: back behind the pet
    backToWander(now);
    dt = 0;
    printf("[today] visitor %s: back on its wander at %d,%d (twin off)%s\n", today::sceneName((uint8_t)s_kind), s_pose.x, s_pose.y,
           s_phase == Phase::Bye ? ", now its goodbye" : "");
  }
  if (s_phase == Phase::Bye && dt >= critter::MOVE_MS) { s_phase = Phase::Leave; s_t0 += critter::MOVE_MS; dt -= critter::MOVE_MS; }   // its goodbye is said (a long pause away leaves nothing to catch up: it is gone at once)
  critter::Pose p;
  switch (s_phase) {
    case Phase::Wander: p = wandering(now); break;
    case Phase::Move: case Phase::Bye: p = critter::move(s_kind, dt, s_from, horizonY()); break;   // (the goodbye is the same move)
    case Phase::Meet: p = critter::meet(s_kind, dt, s_from, s_anchor, horizonY(), MOMENT_STEP_MS); break;
    case Phase::Rejoin: p = critter::rejoin(s_kind, dt, s_from, now - s_lag, horizonY(), MOMENT_STEP_MS); break;
    default: {
      bool gone = false;
      p = critter::leave(s_kind, dt, s_from, gone);
      if (gone) {
        s_phase = Phase::Gone;
        setShown(false);
        printf("[today] visitor %s: gone\n", today::sceneName((uint8_t)s_kind));
        return;
      }
    }
  }
  place(p);
  setShown(true);
}

void setScenery(bool on) {
  s_scenery = on;
  if (!on && s_img) setShown(false);   // both images (a moment's twin too); tick shows the right one again
}

bool hits(int x, int y) {
  if (!s_shown || leaving() || s_phase == Phase::Gone) return false;   // (true during a moment: main ignores the tap, the flowers don't get it)
  const critter::Size s = critter::sizeOf(s_kind);
  return x >= s_pose.x - PAD && x < s_pose.x + s.w + PAD && y >= s_pose.y - PAD && y < s_pose.y + s.h + PAD;
}

bool centre(int& x, int& y) {   // whichever image shows it (the twin during a moment: visitTick needs it there)
  if (!s_shown) return false;
  const critter::Size s = critter::sizeOf(s_kind);
  x = s_pose.x + s.w / 2;
  y = s_pose.y + s.h / 2;
  return true;
}

}  // namespace visitor_view
