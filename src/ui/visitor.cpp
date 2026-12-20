#include "visitor.h"
#include "grove.h"
#include "icons.h"
#include "../core/critter.h"
#include "../ui.h"
#include <stdio.h>

// See visitor.h. One lv_image, no custom draw (LVGL culls and blends the icon), moved with lv_obj_set_pos only on a
// whole-pixel change, its source swapped only on a frame change: at most one small invalidated area a 100 ms step.
namespace visitor_view {
namespace {

using today::Scene;

enum class Phase : uint8_t { Wander, Move, Bye, Leave, Gone };   // Bye = the goodbye's move, then Leave

const lv_image_dsc_t* const ICON[today::VISITOR_COUNT][2] = {   // index = Scene value - 1; frame 1 null = frame 0
  {&icon_visitor_butterfly, &icon_visitor_butterfly_up},
  {&icon_visitor_ladybug,   &icon_visitor_ladybug_r},
  {&icon_visitor_snail,     &icon_visitor_snail_r},
  {&icon_visitor_bird,      &icon_visitor_bird_r},
  {&icon_visitor_hedgehog,  &icon_visitor_hedgehog_r},
  {&icon_visitor_frog,      nullptr},
};
const int PAD = 8;   // the press area reaches this far around the box (a small critter, a child's finger)

lv_obj_t*      s_img = nullptr;
Scene          s_kind = Scene::None;
Phase          s_phase = Phase::Gone;
uint32_t       s_t0 = 0;                 // the move's, the goodbye's or the leave's start
uint32_t       s_lag = 0;                // the time spent in moves: it wanders on from where the move began, not where its path is now
critter::Pose  s_from = {0, 0, 0};       // where the move, the goodbye or the leave set off
critter::Pose  s_pose = {0, 0, 0};       // the last placed pose
const void*    s_src = nullptr;
bool           s_scenery = true;
bool           s_shown = false;

int idx(Scene k) { return (int)k - 1; }

void place(const critter::Pose& p) {
  const lv_image_dsc_t* src = icon(s_kind, p.frame);
  if (src != s_src) { lv_image_set_src(s_img, src); s_src = src; }
  if (lv_obj_get_x(s_img) != p.x || lv_obj_get_y(s_img) != p.y) lv_obj_set_pos(s_img, p.x, p.y);
  s_pose = p;
}

// Its wander pose now: the loop clock less the time it spent in moves (a move ends where it began, and the path
// goes on from there: no jump).
critter::Pose wandering(uint32_t now) { return critter::wander(s_kind, now - s_lag, horizonY()); }

void setShown(bool on) {
  if (on == s_shown) return;
  s_shown = on;
  lv_obj_set_hidden(s_img, !on);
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

void want(Scene k) {
  if (!s_img) return;
  if (!today::isVisitor(k) || !hasIcon(k)) k = Scene::None;
  if (s_phase == Phase::Bye || s_phase == Phase::Leave) return;   // it finishes its goodbye and leaves first, whatever is wanted
  if (k == Scene::None) {
    s_kind = Scene::None;
    s_phase = Phase::Gone;
    setShown(false);
    return;
  }
  if (k == s_kind && s_phase != Phase::Gone) return;         // the same visitor: wandering or moving on
  s_kind = k;
  s_phase = Phase::Wander;
  s_lag = 0;
  s_src = nullptr;                                            // its picture at the next tick
}

bool tap(uint32_t now) {
  if (!s_shown || (s_phase != Phase::Wander && s_phase != Phase::Move)) return false;
  if (s_phase == Phase::Move) {                              // tapped again mid-move: start it again from where the first began
    s_lag += (int32_t)(now - s_t0) > 0 ? now - s_t0 : 0;
  } else {
    s_from = s_pose;
  }
  s_t0 = now;
  s_phase = Phase::Move;
  printf("[today] visitor %s: its move at %d,%d\n", today::sceneName((uint8_t)s_kind), s_pose.x, s_pose.y);
  return true;
}

bool bye(uint32_t now) {
  if (!s_shown || (s_phase != Phase::Wander && s_phase != Phase::Move)) return false;
  if (s_phase == Phase::Wander) s_from = s_pose;             // (from a move in progress it starts again from where that began)
  s_t0 = now;
  s_phase = Phase::Bye;
  return true;
}

bool leaving() { return s_phase == Phase::Bye || s_phase == Phase::Leave; }

void tick(uint32_t now) {
  if (!s_img) return;
  if (s_phase == Phase::Gone || !s_scenery) { setShown(false); return; }
  critter::Pose p;
  uint32_t dt = (int32_t)(now - s_t0) > 0 ? now - s_t0 : 0;   // (the scenery clock is read a little earlier)
  if (s_phase == Phase::Move && dt >= critter::MOVE_MS) { s_lag += dt; s_phase = Phase::Wander; }   // the move is over: it wanders on from where it began
  if (s_phase == Phase::Bye && dt >= critter::MOVE_MS) { s_phase = Phase::Leave; s_t0 += critter::MOVE_MS; dt -= critter::MOVE_MS; }   // its goodbye is said (a long pause away leaves nothing to catch up: it is gone at once)
  switch (s_phase) {
    case Phase::Wander: p = wandering(now); break;
    case Phase::Move: case Phase::Bye: p = critter::move(s_kind, dt, s_from, horizonY()); break;   // (the goodbye is the same move)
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
  if (!on && s_img) setShown(false);
}

bool hits(int x, int y) {
  if (!s_shown || s_phase == Phase::Bye || s_phase == Phase::Leave || s_phase == Phase::Gone) return false;
  const critter::Size s = critter::sizeOf(s_kind);
  return x >= s_pose.x - PAD && x < s_pose.x + s.w + PAD && y >= s_pose.y - PAD && y < s_pose.y + s.h + PAD;
}

bool centre(int& x, int& y) {
  if (!s_shown) return false;
  const critter::Size s = critter::sizeOf(s_kind);
  x = s_pose.x + s.w / 2;
  y = s_pose.y + s.h / 2;
  return true;
}

}  // namespace visitor_view
