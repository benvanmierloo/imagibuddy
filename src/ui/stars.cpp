#include "ui/stars.h"

#include <math.h>
#include <stdio.h>

#include "render/draw.h"

namespace stars {

namespace {

// RGB565 (the draw:: helpers' colours)
constexpr uint16_t GOLD      = 0xFE45;   // (255, 200, 40) earned star
constexpr uint16_t GOLD_RIM  = 0xE4A2;   // (230, 150, 20) its outline
constexpr uint16_t CREAM     = 0xFFDD;   // (255, 248, 236) not yet
constexpr uint16_t GREY_RIM  = 0xA556;   // (167, 171, 181) its outline (theme REST_GREY_RIM)
constexpr uint16_t PETAL     = 0xFA73;   // the flower mark: candy pink petals ...
constexpr uint16_t PETAL_MID = 0xFE87;   // ... round a sunny centre
constexpr uint16_t TWINKLE   = 0xFFFF;
constexpr uint16_t TWINKLE_MID = 0xFFE0;

constexpr int R_OUT = 16, R_IN = 8;      // the outline star; the fill is 2 px / 1 px smaller
constexpr int STAR_DY = 1;               // tips at -16 / +13: centre the star's box in the 44 px slot
constexpr int LEFT = (W - COUNT * SLOT_W) / 2;   // the row's left margin inside the strip

constexpr uint32_t SPARK_STEP_MS = 150;
constexpr int      SPARK_STEPS = 6;

lv_obj_t* s_obj = nullptr;
TapFn     s_onTap = nullptr;
uint8_t   s_count = 0;                   // gold stars shown, 0..COUNT
int8_t    s_sparkSlot = -1;
int8_t    s_sparkStep = -1;
uint32_t  s_sparkAt = 0;

float s_cos[10], s_sin[10];              // the star's ten vertex directions (tip, inner, tip, ...), from 12 o'clock

void initTrig() {
  for (int k = 0; k < 10; k++) {
    const float a = (-90.0f + 36.0f * k) * 3.14159265f / 180.0f;
    s_cos[k] = cosf(a);
    s_sin[k] = sinf(a);
  }
}

// A five-point star: five tip triangles over a disc that covers the inner pentagon, so the triangles'
// anti-aliased bases fall inside solid colour (no seams). Every primitive culls against the clip.
void drawStar(DrawCtx& dc, int cx, int cy, int rOut, int rIn, uint16_t c) {
  for (int t = 0; t < 5; t++) {
    const int k = 2 * t;                                // tip; its inner neighbours are k - 1 and k + 1
    const int a = (k + 9) % 10, b = k + 1;
    draw::fillTriangle(dc, cx + (int)lroundf(rOut * s_cos[k]), cy + (int)lroundf(rOut * s_sin[k]),
                       cx + (int)lroundf(rIn * s_cos[a]), cy + (int)lroundf(rIn * s_sin[a]),
                       cx + (int)lroundf(rIn * s_cos[b]), cy + (int)lroundf(rIn * s_sin[b]), c);
  }
  draw::fillCircle(dc, cx, cy, rIn, c);
}

void drawFlower(DrawCtx& dc, int cx, int cy) {
  if (!draw::visible(dc, cx - 6, cy - 6, 13, 13)) return;
  static const int8_t P[5][2] = {{0, -3}, {3, -1}, {2, 3}, {-2, 3}, {-3, -1}};
  for (const auto& p : P) draw::fillCircle(dc, cx + p[0], cy + p[1], 2, PETAL);
  draw::fillCircle(dc, cx, cy, 1, PETAL_MID);
}

// A four-point twinkle: a plus with a bright centre, `s` px arms.
void drawTwinkle(DrawCtx& dc, int x, int y, int s) {
  if (!draw::visible(dc, x - s, y - s, 2 * s + 1, 2 * s + 1)) return;
  draw::fillRect(dc, x - s, y, 2 * s + 1, 1, TWINKLE);
  draw::fillRect(dc, x, y - s, 1, 2 * s + 1, TWINKLE);
  draw::fillRect(dc, x - 1, y - 1, 3, 3, TWINKLE_MID);
}

void drawCb(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(s_obj, &a);
  for (int i = 0; i < COUNT; i++) {
    const int x0 = a.x1 + LEFT + i * SLOT_W, y0 = a.y1;
    if (!draw::visible(dc, x0, y0, SLOT_W, SLOT_H)) continue;   // cull the whole slot
    const bool earned = i < s_count;
    const int cx = x0 + SLOT_W / 2, cy = y0 + SLOT_H / 2 + STAR_DY;
    drawStar(dc, cx, cy, R_OUT, R_IN, earned ? GOLD_RIM : GREY_RIM);
    drawStar(dc, cx, cy, R_OUT - 2, R_IN - 1, earned ? GOLD : CREAM);
    if (i == COUNT - 1) drawFlower(dc, x0 + SLOT_W - 6, y0 + 7);   // six stars grow a flower
    if (i == s_sparkSlot && s_sparkStep >= 0) {         // the earned-star twinkle: two of four spots per step
      static const int8_t SPOT[4][2] = {{5, 10}, {32, 35}, {6, 36}, {33, 22}};
      const int j = s_sparkStep & 1, s = s_sparkStep < 2 || s_sparkStep >= SPARK_STEPS - 1 ? 2 : 3;
      drawTwinkle(dc, x0 + SPOT[j][0], y0 + SPOT[j][1], s);
      drawTwinkle(dc, x0 + SPOT[j + 2][0], y0 + SPOT[j + 2][1], s);
    }
  }
}

// The screen box of slots [i0, i1] (inclusive).
void invalidateSlots(int i0, int i1) {
  if (!s_obj || i0 < 0 || i1 >= COUNT || i0 > i1) return;
  lv_area_t a;
  lv_obj_get_coords(s_obj, &a);
  lv_area_t r = {a.x1 + LEFT + i0 * SLOT_W, a.y1, a.x1 + LEFT + (i1 + 1) * SLOT_W - 1, a.y2};
  lv_obj_invalidate_area(s_obj, &r);
}

// The whole strip is one target (D6): any press fires the callback.
void onPress(lv_event_t*) {
  if (s_onTap) s_onTap();
}

}  // namespace

lv_obj_t* build(lv_obj_t* screen, int x, int y, TapFn onTap) {
  initTrig();
  s_onTap = onTap;
  s_obj = draw::obj(screen, x, y, W, SLOT_H, drawCb);
  lv_obj_set_clickable(s_obj, true);
  lv_obj_add_event_cb(s_obj, onPress, LV_EVENT_PRESSED, nullptr);
  lv_obj_set_hidden(s_obj, true);                       // actionbar shows it with its page
  return s_obj;
}

void set(uint8_t count) {
  if (count > COUNT) count = COUNT;                     // beyond six the bar stays full
  if (count == s_count) return;
  const int lo = count < s_count ? count : s_count, hi = count < s_count ? s_count : count;
  s_count = count;
  invalidateSlots(lo, hi - 1);                          // only the slots that changed colour
}

uint8_t shown() { return s_count; }

void sparkle(uint32_t now) {
  if (s_count == 0) return;                             // nothing gold to twinkle
  const int slot = s_count - 1;                         // the newest gold star (slot 5 once full)
  if (s_sparkSlot >= 0 && s_sparkSlot != slot) invalidateSlots(s_sparkSlot, s_sparkSlot);   // a running one ends at once
  s_sparkSlot = (int8_t)slot;
  s_sparkStep = -1;
  s_sparkAt = now ? now : 1;
}

void tick(uint32_t now) {
  if (s_sparkSlot < 0) return;
  const uint32_t step = (now - s_sparkAt) / SPARK_STEP_MS;
  const int8_t st = step >= SPARK_STEPS ? -2 : (int8_t)step;
  if (st == s_sparkStep) return;
  invalidateSlots(s_sparkSlot, s_sparkSlot);            // one slot, ~7 times in all (invariant 11)
  if (st == -2) { s_sparkSlot = -1; s_sparkStep = -1; return; }
  s_sparkStep = st;
}

Rect rect() {
  if (!s_obj) return Rect{0, 0, 0, 0};
  lv_area_t a;
  lv_obj_get_coords(s_obj, &a);
  return Rect{(int16_t)a.x1, (int16_t)a.y1, (int16_t)W, (int16_t)SLOT_H};
}

}  // namespace stars
