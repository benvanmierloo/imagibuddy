#include "engine.h"
#include "pet_view.h"          // the one pose-write seam (the rig)
#include "../ui.h"                 // art primitives + geometry accessors
#include "../ui/drink.h"            // the drink glass
#include "../ui/gift.h"             // an accessory in the thought cloud
#include "../ui/icons.h"            // the 40 px wish pictures
#include "../ui/rooms.h"            // the arrow tabs' size: the thought bubble keeps clear of them
#include "../species/registry.h"   // activeSpecies() — specs + anchors from the descriptor
#include <math.h>
#include <stdio.h>

namespace anim {

void Engine::start(uint32_t now) {
  started_ = now;
  loaded_  = false;   // force the pose to be (re)decoded on the next setPose/forcePose
}

bool Engine::setPose(Emotion e) {
  if (e == emotion_ && loaded_) return false;   // unchanged floor — leave the pet as is
  emotion_ = e;
  pet_view::showEmotion(e);                     // the rig's expression for e
  loaded_ = true;
  return true;
}

void Engine::forcePose(Emotion e) {
  emotion_ = e;
  pet_view::showEmotion(e);
  loaded_ = true;
}

// Reset the idle rotation + tic timers — called when the pet (re)enters Happy.
void Engine::enterIdle(uint32_t now) {
  const AnimSet* set = activeSpecies().anims;
  rotIdx_    = 0;
  rotNext_   = now + (set && set->idle.n ? set->idle.cadenceMs : 3500);
  ticActive_ = false;
  ticNext_   = now + 4000;
}

// Advance the idle rotation + tics while Happy. Exactly one pose write per frame:
// step an active tic > start the next tic > advance the face rotation.
void Engine::tickIdle(uint32_t now) {
  if (emotion_ != Emotion::Happy) return;
  const AnimSet* set = activeSpecies().anims;
  if (!set) return;

  if (ticActive_) {                                   // step through the active tic
    const AnimSpec& t = set->tics[ticKind_];
    if ((int32_t)(now - ticStepNext_) >= 0) {        // wrap-safe deadlines (millis() wraps after 49.7 days)
      ticIdx_++;
      if (ticIdx_ < t.n) {
        pet_view::showIdleFrame(t.frames[ticIdx_]);
        ticStepNext_ = now + t.cadenceMs;
      } else {                                        // tic done -> resume the current rotation frame
        ticActive_ = false;
        if (set->idle.n) pet_view::showIdleFrame(set->idle.frames[rotIdx_]);
        ticNext_ = now + 3500 + (now % 5000);         // 3.5–8.5 s until the next tic
      }
    }
  } else if (set->ticN && (int32_t)(now - ticNext_) >= 0) {   // start the next tic (cycles kinds)
    ticKind_   = (ticKind_ + 1) % set->ticN;
    ticActive_ = true; ticIdx_ = 0;
    pet_view::showIdleFrame(set->tics[ticKind_].frames[0]);
    ticStepNext_ = now + set->tics[ticKind_].cadenceMs;
  } else if (set->idle.n && (int32_t)(now - rotNext_) >= 0) {   // idle face rotation
    rotIdx_ = (rotIdx_ + 1) % set->idle.n;
    pet_view::showIdleFrame(set->idle.frames[rotIdx_]);
    rotNext_ = now + set->idle.cadenceMs;
  }
}

}  // namespace anim

// ---------------------------------------------------------------- foreground pool
namespace {

const uint32_t SLEEP_CYCLE_MS = 2400;
const uint32_t SLEEP_STEP_MS = 100;
const int      SLEEP_ZS = 3;
const int      BUBBLES = 4;

// Food: the active species' const image, drawn straight from flash (no buffer,
// no decode). s_foodSrc is what the lv_image currently shows.
lv_obj_t*   s_foodImg;
const void* s_foodSrc = nullptr;
lv_obj_t* s_glass;     int s_glassFill = -1;
// The sleep Z's share ONE object spanning their path: a frame where any Z moved
// invalidates one small area instead of up to six (old + new per Z). Measured on
// the board: the per-area redraw overhead of six areas cost ~20 ms a frame.
lv_obj_t* s_zBox; int s_zX[SLEEP_ZS], s_zY[SLEEP_ZS], s_zSize[SLEEP_ZS] = {0};
lv_obj_t* s_thought;   lv_obj_t* s_thoughtImg;   lv_obj_t* s_thoughtMark;
lv_obj_t* s_fly;       bool s_flyFlap = false;
lv_obj_t* s_bub[BUBBLES]; int s_bubKind[BUBBLES] = {0};   // r (3/4) or -3 (pop sparkle)

const void* s_thoughtSrc = nullptr;   // the picture the thought bubble shows (const image in flash)
const void* s_markSrc = nullptr;      // its corner mark (nullptr = hidden)
const int MARK_CX = 77, MARK_CY = 17; // the mark's centre in the cloud's box: top-right, inside the big lobe (r 34 at 56,35)

// The cloud's shape (thoughtDraw): its lobes reach 52 px either side of the centre, 34 up and 42 down; the
// connector dots lead 55 px out on the head's side. The box is 112 x 92 with the centre at (56, 35), so the
// dots fit on either side when the cloud is mirrored.
const int SCR_W = 320;
const int CLOUD_REACH = 52, CLOUD_DOTS = 55, CLOUD_UP = 34, CLOUD_DOWN = 42;
const int CLOUD_HYST = 12;            // a flipped cloud comes back when its right side has this much to spare
bool s_thoughtLeft = false;           // mirrored: the cloud sits left of the head, its dots point right
int s_thoughtCx = 0, s_thoughtCy = 0; // where it was last placed (the tap target, the debug tap)
bool s_thoughtOn = false;
lv_obj_t* s_thoughtTap = nullptr;     // its touch target (buildThoughtTap)

lv_area_t coords(lv_event_t* e) {
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  return a;
}

// Object boxes: glass 20x26 centred; Z 16x22
// top-left; thought cloud 112x92 anchored (+56,+35); butterfly 31x20 (+15,+9);
// bubble 9x9 centred.
void glassDraw(lv_event_t* e) { DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e); drawDrink(dc, a.x1 + 10, a.y1 + 13, s_glassFill); }
void zDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e);
  for (int i = 0; i < SLEEP_ZS; i++) drawZ(dc, a.x1 + s_zX[i], a.y1 + s_zY[i], s_zSize[i], 0x000F);
}
life::Piece s_thoughtPiece = life::Piece::None;
void thoughtDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e);
  const int x = a.x1 + 56, y = a.y1 + 35;
  draw::fillCircle(dc, x,      y,      34, 0xFFFF);   // thought cloud (holds up to a 64 px picture)
  draw::fillCircle(dc, x - 32, y + 13, 20, 0xFFFF);
  draw::fillCircle(dc, x + 32, y + 13, 20, 0xFFFF);
  draw::fillCircle(dc, x,      y + 22, 20, 0xFFFF);
  const int side = s_thoughtLeft ? 1 : -1;             // the connector dots lead down to the head: left of the cloud, or right of it when mirrored
  draw::fillCircle(dc, x + side * 42, y + 42,  6, 0xFFFF);
  draw::fillCircle(dc, x + side * 52, y + 52,  3, 0xFFFF);
  if (s_thoughtPiece != life::Piece::None) {           // an accessory, in the middle of the cloud
    constexpr int HW = 26;
    int x0, y0, x1, y1;
    gift::pieceBox(s_thoughtPiece, HW, x0, y0, x1, y1);
    gift::drawPiece(dc, s_thoughtPiece, x - (x0 + x1) / 2, y - (y0 + y1) / 2, HW);
  }
}
void flyDraw(lv_event_t* e) { DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e); drawButterfly(dc, a.x1 + 15, a.y1 + 9, s_flyFlap); }
void bubDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e);
  const int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (s_bubKind[i] < 0) drawSparkle(dc, a.x1 + 4, a.y1 + 4, 3, 0xFFFF);   // pop
  else                  drawBubble(dc, a.x1 + 4, a.y1 + 4, s_bubKind[i]);
}

void moveTo(lv_obj_t* o, int x, int y) {
  if (lv_obj_get_x(o) != x || lv_obj_get_y(o) != y) lv_obj_set_pos(o, x, y);
}

// Point an lv_image at a const image (or nothing) only when it changes.
void setSrc(lv_obj_t* img, const void*& cur, const void* src) {
  if (src == cur) return;
  cur = src;
  lv_image_set_src(img, src);
}

// The cloud's centre x (grove-and-rooms D7). It sits up-right of the head (a.dreamCx). The arrow tabs fill
// x < TAB_W and x > 320 - TAB_W for y 86-142, which the cloud's height always crosses, so its visible shape
// stays inside x TAB_W..320 - TAB_W. When the right side would reach the right tab it flips to the left of
// the head (mirrored about the head's centre; the mouth's when the head isn't known), as the speech bubble
// does, and stays there until the right side has CLOUD_HYST px to spare (a breathing head must not flicker it).
int thoughtCx(const SpeciesAnchors& a) {
  const int rightMax = SCR_W - rooms::TAB_W - CLOUD_REACH;                     // the right lobe ends at cx + 52
  if (a.dreamCx <= rightMax - (s_thoughtLeft ? CLOUD_HYST : 0)) {
    s_thoughtLeft = false;
    const int leftMin = rooms::TAB_W + CLOUD_DOTS;                              // the dots end at cx - 55
    return a.dreamCx < leftMin ? leftMin : a.dreamCx;
  }
  int hx = a.mouthX, hy = 0, hw = 0;
  petHeadAnchor(hx, hy, hw);                                                    // leaves hx alone when unknown
  const int cx = 2 * hx - a.dreamCx;                                            // a.dreamCx = hx + hw + 21
  const int lo = rooms::TAB_W + CLOUD_REACH;                                    // the left lobe ends at cx - 52
  const int hi = SCR_W - rooms::TAB_W - CLOUD_DOTS;                             // the dots end at cx + 55
  s_thoughtLeft = true;
  return cx < lo ? lo : cx > hi ? hi : cx;
}

// The wish's touch target: the cloud's body (not the connector dots over the face), moved with it.
void placeThoughtTap(bool on) {
  if (!s_thoughtTap) return;
  if (on) {
    moveTo(s_thoughtTap, s_thoughtCx - CLOUD_REACH, s_thoughtCy - CLOUD_UP);
    draw::show(s_thoughtTap, true);
  } else {
    draw::show(s_thoughtTap, false);
  }
}

anim::ThoughtTapFn s_thoughtTapCb = nullptr;
void onThoughtTap(lv_event_t*) { if (s_thoughtTapCb) s_thoughtTapCb(); }

}  // namespace

namespace anim {

void buildForeground(lv_obj_t* parent) {
  s_foodImg = lv_image_create(parent);
  draw::show(s_foodImg, false);
  s_glass = draw::obj(parent, 0, 0, 20, 26, glassDraw);  draw::show(s_glass, false);
  s_zBox = draw::obj(parent, 0, 0, 16, 22, zDraw);
  draw::show(s_zBox, false);
  s_thought = draw::obj(parent, 0, 0, 112, 92, thoughtDraw);
  s_thoughtImg = lv_image_create(s_thought);   // placed from the picture's own size (showThought)
  s_thoughtMark = lv_image_create(s_thought);  // the corner mark, in front of the picture (showThought)
  draw::show(s_thoughtMark, false);
  draw::show(s_thought, false);
  s_fly = draw::obj(parent, 0, 0, 31, 20, flyDraw);  draw::show(s_fly, false);
  for (int i = 0; i < BUBBLES; i++) {
    s_bub[i] = draw::obj(parent, 0, 0, 9, 9);
    lv_obj_add_event_cb(s_bub[i], bubDraw, LV_EVENT_DRAW_MAIN, (void*)(intptr_t)i);
    draw::show(s_bub[i], false);
  }
}

const lv_image_dsc_t* foodImage(int* w, int* h) {
  const FoodItem* fi = activeSpecies().food;
  if (!fi || !fi->img) return nullptr;
  if (w) *w = fi->w;
  if (h) *h = fi->h;
  return (const lv_image_dsc_t*)fi->img;
}

void showEat(bool active, uint32_t t, Consume kind) {
  const bool water = active && kind == Consume::Water;
  const bool food  = active && kind != Consume::Water;
  int y = 0, step = 0;
  const SpeciesAnchors a = pet_view::anchors();   // live mouth on the rig
  if (active) {
    const bool dropping = t < EAT_DROP_MS;
    y = a.mouthY;
    if (dropping) y = a.foodDropY + (int)((a.mouthY - a.foodDropY) * ((float)t / EAT_DROP_MS));
    step = dropping ? -1 : (int)((t - EAT_DROP_MS) / EAT_BITE_MS);   // 0..EAT_BITES-1
    // Rig (design D7): watch the item come down; the mouth opens as it
    // arrives, then opens and closes once per bite.
    pet_view::lookAt(a.mouthX, y, pet_view::LOOK_PROP);
    if (dropping) pet_view::mouthCue(t * 10 >= EAT_DROP_MS * 6 ? pet_view::Mouth::Open : pet_view::Mouth::Closed);
    else pet_view::mouthCue((t - EAT_DROP_MS) % EAT_BITE_MS < EAT_BITE_MS / 2 ? pet_view::Mouth::Open
                                                                               : pet_view::Mouth::Closed);
  }
  const int mx = a.mouthX;

  // Water: the glass drains in gulps (universal, never per-species).
  if (water) {
    int fill = step < 0 ? 100 : 100 - (step + 1) * 100 / EAT_BITES;
    if (fill < 0) fill = 0;
    moveTo(s_glass, mx - 10, y - 13);
    if (fill != s_glassFill) { s_glassFill = fill; lv_obj_invalidate(s_glass); }
  }
  draw::show(s_glass, water);

  // Food / snack: the species' own image from flash. No art (img null) draws
  // nothing; the eat animation still runs (no borrowed or drawn fallback).
  const FoodItem* fi = kind == Consume::Snack ? activeSpecies().snack : activeSpecies().food;
  const bool showFood = food && fi && fi->img;
  if (showFood) {
    setSrc(s_foodImg, s_foodSrc, fi->img);
    moveTo(s_foodImg, mx - fi->w / 2, y - fi->h / 2);
  }
  draw::show(s_foodImg, showFood);
}

void showSleepZ(bool active, uint32_t sinceStart) {
  if (active) {
    const SpeciesAnchors a = pet_view::anchors();   // beside the live head, clear of the sleep gear
    // The box spans the path (Z cell 16x22 at the largest size).
    const int bx = a.sleepX0 < a.sleepX1 ? a.sleepX0 : a.sleepX1;
    const int by = a.sleepY0 < a.sleepY1 ? a.sleepY0 : a.sleepY1;
    const int bw = (a.sleepX1 > a.sleepX0 ? a.sleepX1 - a.sleepX0 : a.sleepX0 - a.sleepX1) + 16;
    const int bh = (a.sleepY1 > a.sleepY0 ? a.sleepY1 - a.sleepY0 : a.sleepY0 - a.sleepY1) + 22;
    if (lv_obj_get_width(s_zBox) != bw || lv_obj_get_height(s_zBox) != bh) lv_obj_set_size(s_zBox, bw, bh);
    moveTo(s_zBox, bx, by);
    // The Z's step at 10 fps (~2 px a step): each step is a redraw of the box,
    // and they drift slowly anyway.
    const uint32_t t = sinceStart - sinceStart % SLEEP_STEP_MS;
    bool changed = false;
    for (int i = 0; i < SLEEP_ZS; i++) {
      const uint32_t ph = (t + (uint32_t)i * (SLEEP_CYCLE_MS / SLEEP_ZS)) % SLEEP_CYCLE_MS;
      const float p = (float)ph / SLEEP_CYCLE_MS;
      const int s = 1 + (int)(p * 2.0f);          // grows 1 -> 3 as it rises
      const int x = a.sleepX0 + (int)((a.sleepX1 - a.sleepX0) * p) - bx;
      const int y = a.sleepY0 + (int)((a.sleepY1 - a.sleepY0) * p) - by;
      if (x != s_zX[i] || y != s_zY[i] || s != s_zSize[i]) {
        s_zX[i] = x; s_zY[i] = y; s_zSize[i] = s;
        changed = true;
      }
    }
    if (changed) lv_obj_invalidate(s_zBox);
  }
  draw::show(s_zBox, active);
}

// The picture (a wish icon, the species' food or a daydream) draws straight from
// flash (a const image), so the bubble allocates and decodes nothing. It is centred
// on the cloud's middle from its own size: 40 px wishes and 64 px dreams alike.
bool showThought(bool show, const void* img, bool tappable, const void* mark, life::Piece piece) {
  if (!show || (!img && piece == life::Piece::None)) {   // hidden, or no art -> no bubble (and no touch target)
    draw::show(s_thought, false);
    placeThoughtTap(false);
    s_thoughtOn = false;
    s_thoughtLeft = false;   // the next bubble starts from the preferred side
    return false;
  }
  if (piece != s_thoughtPiece) { s_thoughtPiece = piece; lv_obj_invalidate(s_thought); }
  if (img != s_thoughtSrc) {
    setSrc(s_thoughtImg, s_thoughtSrc, img);
    if (img) {
      const lv_image_header_t& h = static_cast<const lv_image_dsc_t*>(img)->header;
      moveTo(s_thoughtImg, 56 - (int)h.w / 2, 35 - (int)h.h / 2);
    }
  }
  if (mark != s_markSrc) {
    if (mark) {
      lv_image_set_src(s_thoughtMark, mark);
      const lv_image_header_t& h = static_cast<const lv_image_dsc_t*>(mark)->header;
      moveTo(s_thoughtMark, MARK_CX - (int)h.w / 2, MARK_CY - (int)h.h / 2);
    }
    s_markSrc = mark;
    draw::show(s_thoughtMark, mark != nullptr);
  }
  const SpeciesAnchors a = pet_view::anchors();   // up-right of the live head, clear of the tabs
  const bool wasLeft = s_thoughtLeft;
  s_thoughtCx = thoughtCx(a);
  s_thoughtCy = a.dreamCy;
  moveTo(s_thought, s_thoughtCx - 56, s_thoughtCy - 35);
  if (wasLeft != s_thoughtLeft) lv_obj_invalidate(s_thought);   // the dots changed side
#ifdef DEBUG_KEYS
  if (!s_thoughtOn || wasLeft != s_thoughtLeft) printf("[bubble] cloud centre %d,%d, %s of the head\n", s_thoughtCx, s_thoughtCy, s_thoughtLeft ? "left" : "right");
#endif
  pet_view::lookAt(s_thoughtCx, s_thoughtCy, pet_view::LOOK_DREAM);   // glance at the bubble
  draw::show(s_thought, true);
  s_thoughtOn = true;
  placeThoughtTap(tappable);
  return true;
}

void buildThoughtTap(lv_obj_t* parent, ThoughtTapFn cb) {
  s_thoughtTapCb = cb;
  s_thoughtTap = lv_obj_create(parent);
  lv_obj_remove_style_all(s_thoughtTap);            // transparent: nothing to draw
  lv_obj_set_size(s_thoughtTap, 2 * CLOUD_REACH, CLOUD_UP + CLOUD_DOWN);
  lv_obj_set_flag(s_thoughtTap, LV_OBJ_FLAG_SCROLLABLE, false);
  lv_obj_set_flag(s_thoughtTap, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_add_event_cb(s_thoughtTap, onThoughtTap, LV_EVENT_PRESSED, nullptr);
  draw::show(s_thoughtTap, false);
}

#ifdef DEBUG_KEYS
bool thoughtCentre(int& x, int& y) {
  x = s_thoughtCx;
  y = s_thoughtCy;
  return s_thoughtOn;
}
#endif

const void* ideaPicture(today::Idea i) {
  switch (i) {
    case today::Idea::Pond:      return &icon_idea_pond;
    case today::Idea::Swing:     return &icon_idea_swing;
    case today::Idea::Treehouse: return &icon_idea_treehouse;
    case today::Idea::Book:      return &icon_idea_book;
    case today::Idea::Catch:     return &icon_idea_catch;
    case today::Idea::Memory:    return &icon_idea_memory;
    case today::Idea::Bath:      return &icon_idea_bathtub;   // a tub with a duck, never the soap wish
    case today::Idea::Cuddle:    return &icon_idea_hug;       // two friends hugging, never a heart
    case today::Idea::None:      break;
  }
  return nullptr;
}

const void* ideaMark() { return &icon_idea_mark; }
const void* dreamMark() { return &icon_dream_mark; }

const void* wishPicture(Wish w) {
  switch (w) {
    case Wish::Food:     { const FoodItem* f = activeSpecies().food; return f ? f->img : nullptr; }
    case Wish::Drink:    return &icon_wish_glass;
    case Wish::Play:     return &icon_wish_ball;
    case Wish::Clean:    return &icon_wish_soap;
    case Wish::Medicine: return &icon_wish_medicine;
    case Wish::None:     break;
  }
  return nullptr;
}

void showButterfly(bool active, uint32_t t, uint32_t period) {
  if (active) {
    const SpeciesAnchors a = pet_view::anchors();
    const float ph = (float)t / period * 6.2832f;                    // one loop
    const int x = a.mouthX + (int)(42.0f * sinf(ph));
    const int y = 80       + (int)(26.0f * sinf(ph * 2.0f));          // figure-8
    const bool flap = (t / 110) & 1;
    moveTo(s_fly, x - 15, y - 9);
    pet_view::lookAt(x, y, pet_view::LOOK_PROP);                      // eyes track the butterfly
    if (flap != s_flyFlap) { s_flyFlap = flap; lv_obj_invalidate(s_fly); }
  }
  draw::show(s_fly, active);
}

void showBubbles(bool active, uint32_t t) {
  const SpeciesAnchors a = pet_view::anchors();
  if (active) pet_view::mouthCue(pet_view::Mouth::Open);   // blowing bubbles
  int newest = -1, nx = 0, ny = 0;
  for (int i = 0; i < BUBBLES; i++) {
    bool on = false;
    if (active) {
      const int bt = (int)t - i * 480;                  // staggered spawn
      const float life = (float)bt / 1500.0f;
      if (bt >= 0 && life < 1.0f) {
        on = true;
        const int x = a.mouthX + (int)(9.0f * sinf(bt / 180.0f + i));
        const int y = a.mouthY - (int)(54.0f * life);
        const int kind = life > 0.82f ? -3 : 3 + (i & 1);
        moveTo(s_bub[i], x - 4, y - 4);
        if (i > newest) { newest = i; nx = x; ny = y; }
        if (kind != s_bubKind[i]) { s_bubKind[i] = kind; lv_obj_invalidate(s_bub[i]); }
      }
    }
    draw::show(s_bub[i], on);
  }
  if (newest >= 0) pet_view::lookAt(nx, ny, pet_view::LOOK_PROP);   // watch the newest bubble
}

void onSpeciesChanged() {
  showEat(false, 0, Consume::Food);
  showSleepZ(false, 0);
  showThought(false, nullptr);
  showButterfly(false, 0, 1);
  showBubbles(false, 0);
}

}  // namespace anim
