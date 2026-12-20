#include "grove.h"
#include "visitor.h"
#include "../core/critter.h"
#include "../ui.h"
#include <math.h>
#include <stdio.h>
#if __has_include("src/core/lv_obj_event_private.h")
#include "src/core/lv_obj_event_private.h"   // lv_hit_test_info_t: the unlocks hit-test their drawn shape
#define GROVE_ADV_HIT 1
#endif

// See grove.h. Every drawing is plain filled rects and pills (draw::fillRect / fillCircle, the direct-fill
// path), each culled against the clip by the draw:: helpers; no triangles, outlines or pictures.

namespace grove_view {
namespace {

using grove::Unlock;
using grove::UNLOCK_FLOWERS;
using grove::UNLOCK_POND;
using grove::UNLOCK_SWING;
using grove::UNLOCK_TREEHOUSE;
using grove::UNLOCK_COUNT;

// The shared layout (D9, tuned in 7.3), for every horizon (all are 165 today: the numbers in the comments are
// for 165). Kept off the pet's box (x 85-234, y 34-193), the arrow tabs (x 0-31 and 288-319, y 86-141), the
// poop boxes (x 35-60 and 251-276, y 147-192), the top bar (y < 26) and the action bar (y >= 196).
const GroveLayout GROVE_DEFAULT = {
  /* treeX  */ 70,            // trunk x 65-74 between the left poops and the pet; hut + canopy x 14-81, y 32-66
  /* swingX */ 260,           // A-frame x 235-285, beam at y 97, feet at 169: inside the gap between the pet and the
                              // right tab; the seat (y 135-138) hangs above the upper right poop
  /* pond   */ 300, 10,       // x 281-319, y 168-182: right of the right poops, below the tab
  /* ball   */ 73, 18,        // story 8: a ~20 px ball at x 63-83, y 173-193, in front of the trunk's foot
  /* flowerX*/ {16, 296, 241, 6, 284, 26, 308, 247},   // left of the left poops, between the pet and the right
                                                       // poops, right of the right poops
  /* flowerDy*/ {28, 29, 27, 29, 28, 29, 27, 28},      // heads at y ~183-189, stems' feet at 192-194
  /* draw   */ {nullptr, nullptr, nullptr, nullptr},
};

// Each unlock's box around its anchor (what is culled, invalidated and hit-tested; an override draws inside it).
struct Box { int16_t dx, dy, w, h; };
const Box TREE_BOX   = {-56, -133, 68, 134};   // anchor: trunk centre on the horizon
const Box SWING_BOX  = {-25, -69, 51, 74};     // anchor: centre between the feet, on the horizon
const Box POND_BOX   = {-19, -7, 39, 15};      // anchor: the pond's centre
const Box FLOWER_BOX = {-3, -11, 7, 12};       // anchor: the stem's foot

// ---- state
lv_obj_t* s_obj[UNLOCK_COUNT] = {};
uint16_t  s_goodDays = 0;
uint8_t   s_level = 0, s_flowers = 0;
bool      s_sceneryOn = true;
bool      s_logged = false;
int       s_hz = 165;
const GroveLayout* s_L = &GROVE_DEFAULT;
// anchors (screen) for the current layout
int s_treeX, s_treeY, s_swingX, s_swingY, s_pondX, s_pondY;
int s_flX[grove::MAX_FLOWERS], s_flY[grove::MAX_FLOWERS];

// the running reaction (one at a time)
Unlock   s_reactU = UNLOCK_COUNT;
int      s_reactFlower = -1;
uint32_t s_reactT0 = 0;
int      s_step[UNLOCK_COUNT] = {};   // drawn step per unlock (0 = at rest)
// taps and the resting ball (story 8)
TapFn       s_tapFn = nullptr;
lv_obj_t*   s_ball = nullptr;
const void* s_ballSrc = nullptr;      // the active animal's kick-ball prop (const, flash); null = no ball
bool        s_ballWant = false;       // main's gate
const int   BALL_DRAW = 20;           // the resting ball's drawn size, px
const int   BALL_PAD = 12;            // its press area reaches this far around it (44 x 44)
const int   POND_PAD = 8, FLOWER_PAD = 8, TRUNK_HALF = 10;
const int   CANOPY_BOTTOM = 92;       // the hut, platform and canopy are above horizon - this; below, the trunk
const uint32_t SWAY_MS = 2400, RIPPLE_MS = 1500, LIGHT_MS = 1600, WIGGLE_MS = 900;

// the wet day's puddle / snow pile (D7)
lv_obj_t* s_puddle = nullptr;
Wet       s_wet = Wet::None;
int       s_pudX = critter::PUDDLE_X, s_pudY = 175;
int       s_pudStep = 0;
uint32_t  s_pudT0 = 0;                // its reaction's start (0 = none)
const int PUDDLE_PAD = 6;
const uint16_t PUD_RIM = 0x2BD7, PUD_WATER = 0x4D5D, PUD_SHINE = 0xC75F;      // blue-dark, blue, pale blue
const uint16_t PILE_RIM = 0x8D38, PILE_SNOW = 0xFFFF, PILE_SHADE = 0xDF5E;   // blue-grey, white, a cool shade

// ---- colours (RGB565)
const uint16_t BARK = 0x8a85, BARK_D = 0x6203, RUNG = 0xc4ec, LEAF_D = 0x3c47, LEAF_L = 0x5d8a;
const uint16_t PLANK = 0xb4a8, PLANK_D = 0x7b45, WALL = 0xdd8e, WALL_D = 0xb46a, ROOF = 0xd28a, ROOF_D = 0xa1e7;
const uint16_t DOOR = 0x6a24, GLASS_DAY = 0x8e1c, GLASS_LIT = 0xff4c;
const uint16_t WOOD = 0x9b26, WOOD_D = 0x6a23, ROPE = 0xe6d3, SEAT = 0xe2aa, SEAT_D = 0xa166;
const uint16_t STEM = 0x2c45, CENTRE = 0xfea0;
const uint16_t PETAL[grove::MAX_FLOWERS] = {0xfb56, 0xffff, 0xfe60, 0xc49f, 0xf8c8, 0xfd20, 0xfdfa, 0x9e7f};

uint16_t mix(uint16_t a, uint16_t b, int t /* 0..255 toward b */) {
  const int r = ((a >> 11) * (255 - t) + (b >> 11) * t) / 255;
  const int g = (((a >> 5) & 63) * (255 - t) + ((b >> 5) & 63) * t) / 255;
  const int bl = ((a & 31) * (255 - t) + (b & 31) * t) / 255;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

bool night() { const SkyPhase p = currentSkyPhase(); return p == PHASE_DUSK || p == PHASE_NIGHT; }

// At dusk and night the wood, leaves and petals sink toward navy, as the indoor rooms do (the lit window and
// the pond's sky-coloured water do not). Set per callback.
int s_dim = 0;
const uint16_t NIGHT_TINT = 0x10a6;
uint16_t sh(uint16_t c) { return s_dim ? mix(c, NIGHT_TINT, s_dim) : c; }

// A true (not pill) ellipse, one 1-px row per scanline: flat ponds read better than a stadium.
void ellipseRows(DrawCtx& dc, int cx, int cy, int rx, int ry, uint16_t c) {
  if (!draw::visible(dc, cx - rx, cy - ry, 2 * rx + 1, 2 * ry + 1)) return;
  for (int dy = -ry; dy <= ry; dy++) {
    const float f = 1.f - (float)(dy * dy) / (float)((ry + 0.5f) * (ry + 0.5f));
    const int half = (int)(rx * sqrtf(f > 0 ? f : 0) + 0.5f);
    draw::fillRect(dc, cx - half, cy + dy, 2 * half + 1, 1, c);
  }
}
// Its outline only (a ripple ring): the two end pixels of every row.
void ellipseRing(DrawCtx& dc, int cx, int cy, int rx, int ry, uint16_t c) {
  if (!draw::visible(dc, cx - rx, cy - ry, 2 * rx + 1, 2 * ry + 1)) return;
  for (int dy = -ry; dy <= ry; dy++) {
    const float f = 1.f - (float)(dy * dy) / (float)((ry + 0.5f) * (ry + 0.5f));
    const int half = (int)(rx * sqrtf(f > 0 ? f : 0) + 0.5f);
    const int w = (dy == -ry || dy == ry) ? 2 * half + 1 : 2;
    if (w > 2) draw::fillRect(dc, cx - half, cy + dy, w, 1, c);
    else { draw::pixel(dc, cx - half, cy + dy, c); draw::pixel(dc, cx + half, cy + dy, c); }
  }
}

// ---- the default drawings (anchor + reaction step)
void drawTreehouse(DrawCtx& dc, int tx, int T, int step) {
  // canopy behind the hut
  draw::fillCircle(dc, tx - 44, T - 106, 12, sh(LEAF_D));
  draw::fillCircle(dc, tx - 24, T - 116, 17, sh(LEAF_D));
  draw::fillCircle(dc, tx - 2, T - 110, 13, sh(LEAF_D));
  draw::fillCircle(dc, tx - 30, T - 122, 9, sh(LEAF_L));
  draw::fillCircle(dc, tx - 6, T - 116, 7, sh(LEAF_L));
  draw::fillCircle(dc, tx - 46, T - 110, 6, sh(LEAF_L));
  // trunk, its foot and a ladder up its face
  draw::fillRect(dc, tx - 5, T - 104, 10, 104, sh(BARK));
  draw::fillRect(dc, tx + 2, T - 104, 3, 104, sh(BARK_D));
  draw::fillRect(dc, tx - 8, T - 3, 16, 3, sh(BARK));
  draw::fillRect(dc, tx - 4, T - 94, 1, 92, sh(RUNG));
  draw::fillRect(dc, tx + 3, T - 94, 1, 92, sh(RUNG));
  for (int y = T - 90; y < T - 4; y += 8) draw::fillRect(dc, tx - 4, y, 8, 2, sh(RUNG));
  // platform
  draw::fillRect(dc, tx - 40, T - 98, 50, 4, sh(PLANK));
  draw::fillRect(dc, tx - 40, T - 94, 50, 1, sh(PLANK_D));
  // the hut: walls, plank lines, a door and a window (lit at night or when tapped)
  draw::fillRect(dc, tx - 36, T - 120, 34, 22, sh(WALL));
  draw::fillRect(dc, tx - 36, T - 113, 34, 1, sh(WALL_D));
  draw::fillRect(dc, tx - 36, T - 106, 34, 1, sh(WALL_D));
  draw::fillRect(dc, tx - 14, T - 113, 8, 15, sh(DOOR));
  draw::fillRect(dc, tx - 31, T - 116, 10, 9, sh(WALL_D));
  draw::fillRect(dc, tx - 30, T - 115, 8, 7, (step || night()) ? GLASS_LIT : GLASS_DAY);
  draw::fillRect(dc, tx - 27, T - 115, 1, 7, sh(WALL_D));
  draw::fillRect(dc, tx - 30, T - 112, 8, 1, sh(WALL_D));
  // a stepped roof (rects, not a triangle: triangles are LVGL draw tasks)
  for (int r = 0; r < 11; r++) draw::fillRect(dc, tx - 41 + 2 * r, T - 121 - r, 44 - 4 * r, 1, r == 0 ? sh(ROOF_D) : sh(ROOF));
}

void drawSwing(DrawCtx& dc, int sx, int T, int step) {
  const int s = step;   // seat sway, px
  // legs: two pairs splayed out to feet just below the horizon (the grass sways in front of them)
  draw::line(dc, sx - 18, T - 66, sx - 24, T + 4, sh(WOOD));
  draw::line(dc, sx - 17, T - 66, sx - 23, T + 4, sh(WOOD_D));
  draw::line(dc, sx + 18, T - 66, sx + 24, T + 4, sh(WOOD));
  draw::line(dc, sx + 17, T - 66, sx + 23, T + 4, sh(WOOD_D));
  draw::fillRect(dc, sx - 22, T - 68, 45, 3, sh(WOOD));
  draw::fillRect(dc, sx - 22, T - 66, 45, 1, sh(WOOD_D));
  // ropes and the seat
  draw::line(dc, sx - 8, T - 65, sx - 8 + s, T - 30, sh(ROPE));
  draw::line(dc, sx + 8, T - 65, sx + 8 + s, T - 30, sh(ROPE));
  draw::fillRect(dc, sx - 11 + s, T - 30, 23, 3, sh(SEAT));
  draw::fillRect(dc, sx - 11 + s, T - 27, 23, 1, sh(SEAT_D));
}

void drawPond(DrawCtx& dc, int px, int py, int step) {
  ellipseRows(dc, px, py, 19, 7, mix(GROUND_COLOR, 0xFFFF, 110));   // a lighter rim (stones / sand)
  ellipseRows(dc, px, py + 1, 16, 5, SKY_COLOR);                     // the water mirrors the sky
  const uint16_t shine = mix(SKY_COLOR, 0xFFFF, 150);
  if (step) ellipseRing(dc, px, py + 1, 3 + 4 * step, 1 + step, shine);
  else { draw::fillRect(dc, px - 9, py - 1, 6, 1, shine); draw::fillRect(dc, px + 4, py + 2, 4, 1, shine); }
}

void drawFlower(DrawCtx& dc, int fx, int fy, int step, uint16_t petal) {
  const int hx = fx + step, hy = fy - 8;   // a wiggle leans the head
  draw::fillRect(dc, fx, fy - 5, 1, 6, sh(STEM));
  draw::fillRect(dc, fx + step / 2, fy - 7, 1, 2, sh(STEM));
  draw::pixel(dc, fx + 1, fy - 3, sh(STEM));
  draw::fillRect(dc, hx - 1, hy - 2, 3, 5, sh(petal));
  draw::fillRect(dc, hx - 2, hy - 1, 5, 3, sh(petal));
  draw::pixel(dc, hx, hy, sh(CENTRE));
}

// ---- object callbacks
void treeCb(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  s_dim = night() ? 100 : 0;
  if (s_L->draw[UNLOCK_TREEHOUSE]) s_L->draw[UNLOCK_TREEHOUSE](dc, s_treeX, s_treeY, s_step[UNLOCK_TREEHOUSE]);
  else drawTreehouse(dc, s_treeX, s_treeY, s_step[UNLOCK_TREEHOUSE]);
}
void swingCb(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  s_dim = night() ? 100 : 0;
  if (s_L->draw[UNLOCK_SWING]) s_L->draw[UNLOCK_SWING](dc, s_swingX, s_swingY, s_step[UNLOCK_SWING]);
  else drawSwing(dc, s_swingX, s_swingY, s_step[UNLOCK_SWING]);
}
void pondCb(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  if (s_L->draw[UNLOCK_POND]) s_L->draw[UNLOCK_POND](dc, s_pondX, s_pondY, s_step[UNLOCK_POND]);
  else drawPond(dc, s_pondX, s_pondY, s_step[UNLOCK_POND]);
}
// The puddle: a darker rim, the water, two highlights; a ripple draws spreading rings. The pile: a half-ellipse
// mound on its base row with a blue-grey rim, a cool shade along its foot and a glint; a puff bobs its top.
void puddleCb(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  s_dim = night() ? 100 : 0;                      // dusk and night sink it toward navy, as the flowers (the weather runs to bedtime)
  const int cx = s_pudX, cy = s_pudY;
  if (s_wet == Wet::Puddle) {
    ellipseRows(dc, cx, cy + 1, 18, 4, sh(PUD_RIM));
    ellipseRows(dc, cx, cy + 1, 16, 3, sh(PUD_WATER));
    if (s_pudStep) ellipseRing(dc, cx, cy + 1, 3 + 4 * s_pudStep, s_pudStep, sh(PUD_SHINE));
    else { draw::fillRect(dc, cx - 9, cy, 6, 1, sh(PUD_SHINE)); draw::fillRect(dc, cx + 4, cy + 2, 4, 1, sh(PUD_SHINE)); }
  } else if (s_wet == Wet::Pile) {
    const int base = cy + 5, ry = 7 + s_pudStep;
    for (int dy = 0; dy <= ry + 1; dy++) {          // the rim, one row taller and a pixel wider than the snow
      const float f = 1.f - (float)(dy * dy) / (float)((ry + 1.5f) * (ry + 1.5f));
      const int half = (int)(19 * sqrtf(f > 0 ? f : 0) + 0.5f);
      if (half > 0) draw::fillRect(dc, cx - half, base - dy, 2 * half + 1, 1, sh(PILE_RIM));
    }
    for (int dy = 0; dy <= ry; dy++) {
      const float f = 1.f - (float)(dy * dy) / (float)((ry + 0.5f) * (ry + 0.5f));
      const int half = (int)(18 * sqrtf(f > 0 ? f : 0) + 0.5f) - (dy == 0 ? 1 : 0);
      if (half > 0) draw::fillRect(dc, cx - half, base - dy, 2 * half + 1, 1, sh(dy < 2 ? PILE_SHADE : PILE_SNOW));
    }
    draw::fillRect(dc, cx - 6, base - ry + 2, 4, 1, sh(PILE_SHADE));   // a little dip on the left of the top
    draw::pixel(dc, cx + 5, base - ry + 2, sh(PUD_SHINE));              // a glint
  }
}

void flowersCb(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  s_dim = night() ? 100 : 0;
  for (int i = 0; i < s_flowers; i++) {
    if (!draw::visible(dc, s_flX[i] + FLOWER_BOX.dx, s_flY[i] + FLOWER_BOX.dy, FLOWER_BOX.w, FLOWER_BOX.h)) continue;
    const int step = (s_reactU == UNLOCK_FLOWERS && s_reactFlower == i) ? s_step[UNLOCK_FLOWERS] : 0;
    if (s_L->draw[UNLOCK_FLOWERS]) s_L->draw[UNLOCK_FLOWERS](dc, s_flX[i], s_flY[i], step);
    else drawFlower(dc, s_flX[i], s_flY[i], step, PETAL[i]);
  }
}

Rect boxAt(const Box& b, int x, int y) { return Rect{(int16_t)(x + b.dx), (int16_t)(y + b.dy), b.w, b.h}; }

void place(lv_obj_t* o, const Rect& r) {
  if (!o) return;
  if (lv_obj_get_x(o) != r.x || lv_obj_get_y(o) != r.y) lv_obj_set_pos(o, r.x, r.y);
  if (lv_obj_get_width(o) != r.w || lv_obj_get_height(o) != r.h) lv_obj_set_size(o, r.w, r.h);
}

Rect flowersBox() {
  if (!s_flowers) return Rect{0, 0, 0, 0};
  int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999;
  for (int i = 0; i < s_flowers; i++) {
    const Rect r = boxAt(FLOWER_BOX, s_flX[i], s_flY[i]);
    if (r.x < x0) x0 = r.x;
    if (r.y < y0) y0 = r.y;
    if (r.x + r.w > x1) x1 = r.x + r.w;
    if (r.y + r.h > y1) y1 = r.y + r.h;
  }
  return Rect{(int16_t)x0, (int16_t)y0, (int16_t)(x1 - x0), (int16_t)(y1 - y0)};
}

// The flower under a press (8 px around each; the nearest centre wins); -1 = none.
int flowerAt(int x, int y) {
  int best = -1, bestD = 1 << 30;
  for (int i = 0; i < s_flowers; i++) {
    const Rect r = boxAt(FLOWER_BOX, s_flX[i], s_flY[i]);
    if (x < r.x - FLOWER_PAD || x >= r.x + r.w + FLOWER_PAD || y < r.y - FLOWER_PAD || y >= r.y + r.h + FLOWER_PAD) continue;
    const int dx = x - (r.x + r.w / 2), dy = y - (r.y + r.h / 2), d = dx * dx + dy * dy;
    if (d < bestD) { bestD = d; best = i; }
  }
  return best;
}

lv_point_t pressPoint() {
  lv_point_t p = {0, 0};
  if (lv_indev_t* in = lv_indev_active()) lv_indev_get_point(in, &p);
  return p;
}

// LV_EVENT_HIT_TEST (ADV_HITTEST): the drawn shape, not the box. The treehouse: its hut, platform and canopy,
// or its trunk; the flowers: near a flower. (The click area, ext included, was already checked.)
#ifdef GROVE_ADV_HIT
void hitTest(lv_event_t* e) {
  lv_hit_test_info_t* info = static_cast<lv_hit_test_info_t*>(lv_event_get_param(e));
  const Unlock u = (Unlock)(intptr_t)lv_event_get_user_data(e);
  const int x = info->point->x, y = info->point->y;
  if (u == UNLOCK_TREEHOUSE) info->res = y <= s_treeY - CANOPY_BOTTOM || (x >= s_treeX - TRUNK_HALF && x <= s_treeX + TRUNK_HALF);
  else if (u == UNLOCK_FLOWERS) {   // near a flower, but the pond's own box is the pond's (flowers stand on its bank)
    const Rect p = rect(UNLOCK_POND);
    const bool onPond = p.w && x >= p.x && x < p.x + p.w && y >= p.y && y < p.y + p.h;
    info->res = !onPond && flowerAt(x, y) >= 0;
  }
}
#endif

Rect puddleBox() {
  return Rect{(int16_t)(s_pudX - critter::PUDDLE_HALF_W), (int16_t)(s_pudY - critter::PUDDLE_UP),
              (int16_t)(2 * critter::PUDDLE_HALF_W + 1), (int16_t)(critter::PUDDLE_UP + critter::PUDDLE_DOWN + 1)};
}
bool puddleShown() { return s_puddle && !lv_obj_is_hidden(s_puddle); }
bool puddleHitsBox(int x, int y) {
  if (!puddleShown()) return false;
  const Rect r = puddleBox();
  return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}
void applyPuddle() {
  if (!s_puddle) return;
  draw::show(s_puddle, s_wet != Wet::None && s_sceneryOn);
}

void onPress(lv_event_t* e) {
  int what = (int)(intptr_t)lv_event_get_user_data(e);
  const lv_point_t p = pressPoint();
  if (what != TAP_VISITOR && visitor_view::hits(p.x, p.y)) what = TAP_VISITOR;   // the visitor first (D7)
  else if (what != TAP_PUDDLE && puddleHitsBox(p.x, p.y)) what = TAP_PUDDLE;    // then the puddle (a flower's pad reaches it)
  const int flower = what == UNLOCK_FLOWERS ? flowerAt(p.x, p.y) : -1;
  printf("[grove] press %s %d at %d,%d\n", what == TAP_VISITOR ? "visitor" : what == TAP_PUDDLE ? "puddle" : what == TAP_BALL ? "ball"
         : what == UNLOCK_POND ? "pond" : what == UNLOCK_SWING ? "swing" : what == UNLOCK_TREEHOUSE ? "treehouse" : "flower", flower,
         (int)p.x, (int)p.y);
  if (s_tapFn) s_tapFn(what, flower);
}

// One unlock object takes presses: clickable, PRESSED -> onPress; ADV hit test where its shape is not its box.
void makeTappable(lv_obj_t* o, int what, bool adv, int pad) {
  lv_obj_set_clickable(o, true);
#ifdef GROVE_ADV_HIT
  lv_obj_set_adv_hittest(o, adv);
  if (adv) lv_obj_add_event_cb(o, hitTest, LV_EVENT_HIT_TEST, (void*)(intptr_t)what);
#else
  lv_obj_set_adv_hittest(o, false);   // (no private header: the box is the hit area)
  (void)adv;
#endif
  if (pad) lv_obj_set_ext_click_area(o, pad);
  lv_obj_add_event_cb(o, onPress, LV_EVENT_PRESSED, (void*)(intptr_t)what);
}

void applyBall() {
  if (!s_ball) return;
  const bool on = s_ballSrc && s_ballWant && s_sceneryOn;
  if (on == !lv_obj_is_hidden(s_ball)) return;
  draw::show(s_ball, on);
  printf("[grove] ball %s\n", on ? "resting in the grass" : "hidden");
}

// The active animal's ball (layout(): boot and every swap) at the layout's spot.
void placeBall() {
  if (!s_ball) return;
  const Species& sp = activeSpecies();
  const void* src = (sp.caps & CAP_KICK) ? sp.ball : nullptr;
  if (src && src != s_ballSrc) lv_image_set_src(s_ball, src);   // CONTAIN re-scales it to the 20 x 20 box
  s_ballSrc = src;
  int bx, by;
  ballSpot(bx, by);
  if (lv_obj_get_x(s_ball) != bx - BALL_DRAW / 2 || lv_obj_get_y(s_ball) != by - BALL_DRAW / 2)
    lv_obj_set_pos(s_ball, bx - BALL_DRAW / 2, by - BALL_DRAW / 2);
  applyBall();
  printf("[grove] ball %s at %d,%d\n", src ? "shown for this animal" : "none for this animal", bx, by);
}

// Show / hide every object for the count and the scenery flag; place the flowers' box (it grows with them).
void apply() {
  for (int u = 0; u < UNLOCK_COUNT; u++) {
    const bool on = s_sceneryOn && grove::shows((Unlock)u, s_goodDays);
    draw::show(s_obj[u], on);
  }
  if (s_flowers) place(s_obj[UNLOCK_FLOWERS], flowersBox());
  applyBall();
  applyPuddle();
}

// Repaint one flower's box (2 px of slack left and right for the wiggle). Rects here are in Grove-tile
// coordinates (what place() hands lv_obj_set_pos) but lv_obj_invalidate_area takes display coordinates
// (it clips to obj->coords, then lv_inv_area), so shift by where the tile's content origin sits on screen:
// the object's own coords minus its position in the tile. Zero while the Grove tile is on screen (no slide).
void invalidateFlower(const Rect& r) {
  lv_obj_t* o = s_obj[UNLOCK_FLOWERS];
  if (!o || !r.w) return;
  lv_area_t c;
  lv_obj_get_coords(o, &c);
  const int ox = c.x1 - lv_obj_get_x(o), oy = c.y1 - lv_obj_get_y(o);
  lv_area_t a = {ox + r.x - 2, oy + r.y, ox + r.x + r.w + 1, oy + r.y + r.h - 1};
  lv_obj_invalidate_area(o, &a);
}

}  // namespace

void buildBack(lv_obj_t* tile) {
  s_obj[UNLOCK_TREEHOUSE] = draw::obj(tile, 0, 0, 1, 1, treeCb);
  s_obj[UNLOCK_POND]      = draw::obj(tile, 0, 0, 1, 1, pondCb);
  s_obj[UNLOCK_SWING]     = draw::obj(tile, 0, 0, 1, 1, swingCb);
  draw::show(s_obj[UNLOCK_TREEHOUSE], false);
  draw::show(s_obj[UNLOCK_POND], false);
  draw::show(s_obj[UNLOCK_SWING], false);
  makeTappable(s_obj[UNLOCK_TREEHOUSE], UNLOCK_TREEHOUSE, true, 0);
  makeTappable(s_obj[UNLOCK_POND], UNLOCK_POND, false, POND_PAD);
  makeTappable(s_obj[UNLOCK_SWING], UNLOCK_SWING, false, 0);
}

void buildFront(lv_obj_t* tile) {
  s_obj[UNLOCK_FLOWERS] = draw::obj(tile, 0, 0, 1, 1, flowersCb);
  draw::show(s_obj[UNLOCK_FLOWERS], false);
  makeTappable(s_obj[UNLOCK_FLOWERS], UNLOCK_FLOWERS, true, FLOWER_PAD);
  layout();
}

void buildBall(lv_obj_t* tile) {
  s_ball = lv_image_create(tile);
  lv_obj_set_scrollable(s_ball, false);
  lv_obj_set_size(s_ball, BALL_DRAW, BALL_DRAW);
  lv_image_set_inner_align(s_ball, LV_IMAGE_ALIGN_CONTAIN);   // the 80 px prop drawn at 20 px (scale 64), no transform style
  makeTappable(s_ball, TAP_BALL, false, BALL_PAD);
  draw::show(s_ball, false);
  placeBall();
}

void buildPuddle(lv_obj_t* tile) {
  s_puddle = draw::obj(tile, 0, 0, 1, 1, puddleCb);
  draw::show(s_puddle, false);
  makeTappable(s_puddle, TAP_PUDDLE, false, PUDDLE_PAD);
  place(s_puddle, puddleBox());
}

void setWet(Wet w) {
  if (w == s_wet) return;
  s_wet = w;
  s_pudStep = 0; s_pudT0 = 0;
  applyPuddle();
  if (s_puddle) lv_obj_invalidate(s_puddle);
  const Rect r = puddleBox();
  printf("[grove] puddle %s at %d,%d %dx%d\n", w == Wet::Puddle ? "a puddle" : w == Wet::Pile ? "a snow pile" : "none", r.x, r.y, r.w, r.h);
}

Wet wet() { return s_wet; }

Rect puddleRect() { return puddleShown() ? puddleBox() : Rect{0, 0, 0, 0}; }

void reactPuddle(uint32_t now) {
  if (!puddleShown()) return;
  s_pudT0 = now ? now : 1;
}

void onTap(TapFn fn) { s_tapFn = fn; }

void tapTarget(lv_obj_t* o, int what, int pad) { makeTappable(o, what, false, pad); }

void showBall(bool want) {
  if (want == s_ballWant) return;
  s_ballWant = want;
  applyBall();
}

bool ballShown() { return s_ball && !lv_obj_is_hidden(s_ball); }

bool tapPoint(int what, int flower, int& x, int& y) {
  if (what == TAP_BALL) { if (!ballShown()) return false; ballSpot(x, y); return true; }
  if (what == TAP_VISITOR) return visitor_view::centre(x, y);
  if (what == TAP_PUDDLE) { if (!puddleShown()) return false; x = s_pudX; y = s_pudY + 1; return true; }
  if (what < 0 || what >= UNLOCK_COUNT || !shown((Unlock)what)) return false;
  Rect r;
  switch (what) {
    case UNLOCK_TREEHOUSE: x = s_treeX - 19; y = s_treeY - 109; return true;   // the hut's middle
    case UNLOCK_FLOWERS:   r = flowerRect(flower < 0 ? 0 : flower); if (!r.w) return false; break;
    default:               r = rect((Unlock)what); break;
  }
  x = r.x + r.w / 2;
  y = r.y + r.h / 2;
  return true;
}

void layout() {
  const Biome* bio = activeSpecies().biome;
  s_L = (bio && bio->grove) ? bio->grove : &GROVE_DEFAULT;
  s_hz = horizonY();
  s_treeX = s_L->treeX;   s_treeY = s_hz;
  s_swingX = s_L->swingX; s_swingY = s_hz;
  s_pondX = s_L->pondX;   s_pondY = s_hz + s_L->pondDy;
  for (int i = 0; i < grove::MAX_FLOWERS; i++) { s_flX[i] = s_L->flowerX[i]; s_flY[i] = s_hz + s_L->flowerDy[i]; }
  s_reactU = UNLOCK_COUNT;
  for (int u = 0; u < UNLOCK_COUNT; u++) s_step[u] = 0;
  place(s_obj[UNLOCK_TREEHOUSE], boxAt(TREE_BOX, s_treeX, s_treeY));
  place(s_obj[UNLOCK_SWING], boxAt(SWING_BOX, s_swingX, s_swingY));
  place(s_obj[UNLOCK_POND], boxAt(POND_BOX, s_pondX, s_pondY));
  s_pudX = s_L->puddleX ? s_L->puddleX : critter::PUDDLE_X;
  s_pudY = s_hz + (s_L->puddleX ? s_L->puddleDy : critter::PUDDLE_DY);
  s_pudStep = 0; s_pudT0 = 0;
  if (s_puddle) { lv_obj_invalidate(s_puddle); place(s_puddle, puddleBox()); lv_obj_invalidate(s_puddle); }
  apply();
  placeBall();
  for (lv_obj_t* o : s_obj) if (o) lv_obj_invalidate(o);
}

void set(uint16_t goodDays) {
  const uint8_t lvl = grove::level(goodDays), fl = grove::flowers(goodDays);
  const bool changed = lvl != s_level || fl != s_flowers;
  s_goodDays = goodDays;
  if (!changed && s_logged) return;
  if (s_obj[UNLOCK_FLOWERS] && s_flowers && fl != s_flowers) lv_obj_invalidate(s_obj[UNLOCK_FLOWERS]);   // the old box
  s_level = lvl;
  s_flowers = fl;
  s_logged = true;
  if (s_obj[UNLOCK_FLOWERS]) {
    apply();
    for (lv_obj_t* o : s_obj) if (o && !lv_obj_is_hidden(o)) lv_obj_invalidate(o);
  }
  printf("[grove] unlocks lvl=%u flowers=%u (good=%u)\n", (unsigned)lvl, (unsigned)fl, (unsigned)goodDays);
}

void setScenery(bool on) {
  if (on == s_sceneryOn) return;
  s_sceneryOn = on;
  if (s_obj[UNLOCK_FLOWERS]) apply();
}

bool shown(Unlock u) {
  return u < UNLOCK_COUNT && s_obj[u] && !lv_obj_is_hidden(s_obj[u]);
}

Rect rect(Unlock u) {
  if (!shown(u)) return Rect{0, 0, 0, 0};
  switch (u) {
    case UNLOCK_TREEHOUSE: return boxAt(TREE_BOX, s_treeX, s_treeY);
    case UNLOCK_SWING:     return boxAt(SWING_BOX, s_swingX, s_swingY);
    case UNLOCK_POND:      return boxAt(POND_BOX, s_pondX, s_pondY);
    default:               return flowersBox();
  }
}

Rect flowerRect(int i) {
  if (!shown(UNLOCK_FLOWERS) || i < 0 || i >= s_flowers) return Rect{0, 0, 0, 0};
  return boxAt(FLOWER_BOX, s_flX[i], s_flY[i]);
}

void ballSpot(int& x, int& y) { x = s_L->ballX; y = s_hz + s_L->ballDy; }

void react(Unlock u, uint32_t now, int flower) {
  if (!shown(u)) return;
  if (s_reactU < UNLOCK_COUNT && s_step[s_reactU]) {   // the one running stops at rest
    s_step[s_reactU] = 0;
    if (s_reactU == UNLOCK_FLOWERS) invalidateFlower(flowerRect(s_reactFlower));
    else lv_obj_invalidate(s_obj[s_reactU]);
  }
  s_reactU = u;
  s_reactFlower = u == UNLOCK_FLOWERS ? (flower >= 0 && flower < s_flowers ? flower : s_flowers - 1) : -1;
  s_reactT0 = now ? now : 1;
}

// The puddle's reaction (beside an unlock's: the two never share an object).
static void tickPuddle(uint32_t now) {
  if (!s_pudT0) return;
  const uint32_t t = now - s_pudT0;
  int step = 0;
  if (s_wet == Wet::Puddle) { if (t < RIPPLE_MS) step = 1 + (int)(t * 3 / RIPPLE_MS); }
  else if (t < WIGGLE_MS) step = ((t / 150) & 1) ? 1 : -1;   // the pile puffs: its top bobs
  if (!step) s_pudT0 = 0;
  if (step != s_pudStep) { s_pudStep = step; if (s_puddle) lv_obj_invalidate(s_puddle); }
}

void tick(uint32_t now) {
  tickPuddle(now);
  if (s_reactU >= UNLOCK_COUNT) return;
  const uint32_t t = now - s_reactT0;
  int step = 0;
  bool done = false;
  switch (s_reactU) {
    case UNLOCK_SWING:   // a damped sway, ~0.8 s a swing
      done = t >= SWAY_MS;
      if (!done) step = (int)lroundf(5.f * (1.f - (float)t / SWAY_MS) * sinf((float)t * 6.2832f / 800.f));
      break;
    case UNLOCK_POND:    // three rings spreading out
      done = t >= RIPPLE_MS;
      if (!done) step = 1 + (int)(t * 3 / RIPPLE_MS);
      break;
    case UNLOCK_TREEHOUSE:
      done = t >= LIGHT_MS;
      if (!done) step = 1;
      break;
    default:             // a flower wiggles
      done = t >= WIGGLE_MS;
      if (!done) step = ((t / 150) & 1) ? 1 : -1;
      break;
  }
  if (step != s_step[s_reactU]) {
    s_step[s_reactU] = step;
    if (s_reactU == UNLOCK_FLOWERS) {
      invalidateFlower(flowerRect(s_reactFlower));
    } else if (s_obj[s_reactU]) {
      lv_obj_invalidate(s_obj[s_reactU]);
    }
  }
  if (done) s_reactU = UNLOCK_COUNT;
}

}  // namespace grove_view
