#include "ui/gift.h"

namespace gift {

namespace {

lv_obj_t* s_obj = nullptr;
HeadAnchorFn s_anchor = nullptr;
life::Piece s_worn = life::Piece::None;
uint32_t s_popAt = 0;
bool s_popping = false;
bool s_dirty = false;      // the worn piece changed: redraw even if the box stays put
// What the draw callback needs (screen coords): head top-centre and the scaled half-width.
int s_ax = 0, s_ay = 0, s_hw = 16;
constexpr int POP_MS = 350;

// Local units: the head's half-width is 32 units; y grows downward from the head anchor (the ear tops),
// and every shape is drawn DY lower, so y = 0 is near the crown's top edge and the ears span |x| 20..32.
constexpr int DY = 6;

struct Pen {
  DrawCtx& dc;
  int ax, ay, hw;
  int X(int u) const { return ax + u * hw / 32; }
  int Y(int u) const { return ay + (u + DY) * hw / 32; }
  int L(int u) const { const int v = u * hw / 32; return v < 1 ? 1 : v; }
  void tri(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    draw::fillTriangle(dc, X(x0), Y(y0), X(x1), Y(y1), X(x2), Y(y2), c);
  }
  void rect(int x, int y, int w, int h, uint16_t c) { draw::fillRect(dc, X(x), Y(y), L(w), L(h), c); }
  void disc(int x, int y, int r, uint16_t c) { draw::fillCircle(dc, X(x), Y(y), L(r), c); }
  void oval(int x, int y, int rx, int ry, uint16_t c) { draw::fillEllipse(dc, X(x), Y(y), L(rx), L(ry), c); }
  void ln(int x0, int y0, int x1, int y1, uint16_t c) { draw::line(dc, X(x0), Y(y0), X(x1), Y(y1), c); }
};

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// RGB565 literals.
constexpr uint16_t PINK = 0xFADA, PINK_D = 0xC10E, GOLD = 0xFEA0, GOLD_D = 0xCD40, GEM = 0x5C1F,
                   RED = 0xE8A5, WHITE = 0xFFFF, CREAM = 0xF7BE, BLUE = 0x4A9F, BLUE_D = 0x2A5A, GREY = 0xC618;
constexpr uint16_t LEAF = rgb(80, 170, 70), LEAF_D = rgb(50, 125, 55), YELLOW = rgb(255, 214, 60),
                   LILAC = rgb(196, 150, 255), ROSE = rgb(255, 120, 170), ORANGE = rgb(255, 150, 40),
                   SKY = rgb(70, 160, 255), PURPLE = rgb(150, 90, 230), TEAL = rgb(40, 180, 175),
                   TEAL_D = rgb(25, 130, 130), STRAW = rgb(245, 205, 110), STRAW_D = rgb(200, 150, 70),
                   CHERRY = rgb(225, 30, 60), INK = rgb(70, 60, 95), RUBY = rgb(230, 40, 70), PEARL = rgb(255, 250, 235);

// A five-petal-ish flower: a cross of two pills and a centre.
void flower(Pen& p, int x, int y, int r, uint16_t petal) {
  p.oval(x, y, r, r * 3 / 5, petal);
  p.oval(x, y, r * 3 / 5, r, petal);
  p.disc(x, y, r * 2 / 5, YELLOW);
}

// Each piece's reach in units (before DY), inclusive: x0, y0, x1, y1. Index = Piece value.
struct Box { int8_t x0, y0, x1, y1; };
constexpr Box BOX[life::PIECE_COUNT + 1] = {
  {0, 0, 0, 0},          // None
  {3, -6, 25, 10},       // Bow
  {-22, -9, -10, 7},     // Star
  {-16, -14, 16, 6},     // Tiara
  {-23, 10, 23, 17},     // Sweatband
  {-21, -18, 37, 7},     // Nightcap
  {-21, -29, 21, 4},     // Chef
  {-27, -6, 27, 8},      // FlowerCrown
  {-12, -25, 15, 8},     // PartyHat
  {-21, -11, 21, 8},     // RainbowBand
  {-19, -20, 19, 7},     // GoldCrown
  {-35, -16, 35, 11},    // SunHat
  {-25, -18, 25, 14},    // Beanie
  {-19, -24, 19, 7},     // BunnyEars
  {-32, -8, 32, 14},     // Headphones
  {-28, -22, -10, 7},    // Feather
  {8, -4, 29, 19},       // CherryClip
};

}  // namespace

void drawPiece(DrawCtx& dc, life::Piece piece, int ax, int ay, int hw) {
  if (piece == life::Piece::None || hw < 4) return;
  Pen p{dc, ax, ay, hw};
  switch (piece) {
    case life::Piece::Bow:                    // a bow on the right of the crown
      p.tri(14, 2, 3, -6, 3, 10, PINK);
      p.tri(14, 2, 25, -6, 25, 10, PINK);
      p.disc(14, 2, 4, PINK_D);
      break;
    case life::Piece::Star:                   // a star clip on the left
      p.tri(-16, -9, -22, 3, -10, 3, GOLD);
      p.tri(-16, 7, -22, -3, -10, -3, GOLD);
      p.disc(-16, -1, 2, GOLD_D);
      break;
    case life::Piece::Tiara:                  // gold band with three points and a gem
      p.tri(-15, 3, -7, 3, -11, -9, GOLD);
      p.tri(-6, 3, 6, 3, 0, -14, GOLD);
      p.tri(7, 3, 15, 3, 11, -9, GOLD);
      p.rect(-16, 1, 32, 5, GOLD);
      p.rect(-16, 5, 32, 1, GOLD_D);
      p.disc(0, -3, 2, GEM);
      break;
    case life::Piece::Sweatband:              // a red band across the forehead
      p.rect(-23, 10, 46, 7, RED);
      p.rect(-23, 12, 46, 2, WHITE);
      break;
    case life::Piece::Nightcap:               // a drooping blue cap with a pompom
      p.tri(-20, 5, 20, 5, 32, -4, BLUE);
      p.tri(-20, 5, 20, 5, 6, -18, BLUE);
      p.rect(-21, 2, 42, 5, CREAM);
      p.disc(32, -4, 5, WHITE);
      p.rect(-12, -4, 4, 3, BLUE_D);
      break;
    case life::Piece::Chef:                   // a tall white hat: puffs on a band
      p.disc(-10, -12, 10, GREY);
      p.disc(10, -12, 10, GREY);
      p.disc(0, -18, 11, GREY);
      p.disc(-10, -12, 9, WHITE);
      p.disc(10, -12, 9, WHITE);
      p.disc(0, -18, 10, WHITE);
      p.rect(-14, -12, 28, 15, WHITE);
      p.rect(-14, 1, 28, 3, GREY);
      break;
    case life::Piece::FlowerCrown:            // a green vine with four flowers across the crown
      p.oval(0, 3, 24, 2, LEAF);
      p.oval(-12, 0, 3, 2, LEAF_D);
      p.oval(12, 0, 3, 2, LEAF_D);
      flower(p, -20, 2, 6, ROSE);
      flower(p, -7, 0, 6, WHITE);
      flower(p, 7, 0, 6, LILAC);
      flower(p, 20, 2, 6, ROSE);
      break;
    case life::Piece::PartyHat:               // a tilted cone with dots, a pink rim and a pompom
      p.tri(-11, 5, 11, 5, 4, -21, SKY);
      p.disc(-3, 0, 2, YELLOW);
      p.disc(4, -5, 2, ROSE);
      p.disc(2, -12, 2, YELLOW);
      p.oval(0, 5, 12, 2, ROSE);
      p.disc(4, -21, 4, YELLOW);
      break;
    case life::Piece::RainbowBand: {          // a headband with a rainbow arch standing on clouds
      // The arch is stacked discs cut off at the band: clip the lower halves away (both the helpers' clip
      // and the layer's, which LVGL's own path reads), then restore.
      // A strip wholly below the cut skips the arch (never write an inverted clip area).
      const int cut = p.Y(4);
      if (cut >= dc.clip.y1 && cut >= dc.layer->_clip_area.y1) {
        const lv_area_t keepDc = dc.clip, keepLayer = dc.layer->_clip_area;
        if (dc.clip.y2 > cut) dc.clip.y2 = cut;
        if (dc.layer->_clip_area.y2 > cut) dc.layer->_clip_area.y2 = cut;
        p.disc(0, 4, 15, RED);
        p.disc(0, 4, 13, ORANGE);
        p.disc(0, 4, 11, YELLOW);
        p.disc(0, 4, 9, LEAF);
        p.disc(0, 4, 7, SKY);
        p.disc(0, 4, 5, WHITE);
        dc.clip = keepDc;
        dc.layer->_clip_area = keepLayer;
      }
      p.oval(0, 5, 21, 2, ROSE);
      p.disc(-14, 3, 5, WHITE);
      p.disc(-9, 5, 3, WHITE);
      p.disc(14, 3, 5, WHITE);
      p.disc(9, 5, 3, WHITE);
      break;
    }
    case life::Piece::GoldCrown:              // a tall crown: five points, pearls, a ruby and two sapphires
      p.tri(-17, 0, -10, 0, -17, -14, GOLD);
      p.tri(-13, 0, -3, 0, -8, -11, GOLD);
      p.tri(-6, 0, 6, 0, 0, -18, GOLD);
      p.tri(3, 0, 13, 0, 8, -11, GOLD);
      p.tri(10, 0, 17, 0, 17, -14, GOLD);
      p.rect(-17, -2, 35, 8, GOLD);
      p.rect(-17, 4, 35, 2, GOLD_D);
      p.disc(-17, -14, 2, PEARL);
      p.disc(0, -18, 2, PEARL);
      p.disc(17, -14, 2, PEARL);
      p.disc(0, 1, 3, RUBY);
      p.disc(-10, 1, 2, GEM);
      p.disc(10, 1, 2, GEM);
      break;
    case life::Piece::SunHat:                 // a wide straw hat with a pink ribbon and a flower
      p.oval(0, -6, 15, 10, STRAW);
      p.rect(-15, -5, 30, 4, ROSE);
      p.oval(0, 6, 33, 5, STRAW_D);
      p.oval(0, 4, 33, 5, STRAW);
      flower(p, 11, -4, 5, WHITE);
      break;
    case life::Piece::Beanie:                 // a teal knitted beanie with a ribbed cuff and a pompom
      p.oval(0, 0, 22, 12, TEAL);
      p.oval(0, 9, 24, 4, TEAL_D);
      p.rect(-13, 6, 2, 6, TEAL);
      p.rect(-1, 6, 2, 6, TEAL);
      p.rect(11, 6, 2, 6, TEAL);
      p.disc(0, -13, 5, CREAM);
      break;
    case life::Piece::BunnyEars:              // white bunny ears with pink insides on a pink band
      p.oval(-9, -11, 6, 13, GREY);
      p.oval(9, -9, 6, 13, GREY);
      p.oval(-9, -11, 5, 12, WHITE);
      p.oval(9, -9, 5, 12, WHITE);
      p.oval(-9, -10, 2, 8, ROSE);
      p.oval(9, -8, 2, 8, ROSE);
      p.oval(0, 4, 18, 2, ROSE);
      break;
    case life::Piece::Headphones:             // a band from ear to ear and two big cups over the ears
      p.oval(0, -3, 22, 3, INK);
      p.oval(0, -3, 19, 1, PURPLE);
      p.oval(-25, 5, 7, 9, INK);
      p.oval(25, 5, 7, 9, INK);
      p.oval(-25, 5, 4, 6, ROSE);
      p.oval(25, 5, 4, 6, ROSE);
      break;
    case life::Piece::Feather:                // a peacock feather tucked in on the left
      p.tri(-14, 5, -27, -7, -24, -21, TEAL);
      p.tri(-14, 5, -14, -13, -24, -21, TEAL);
      p.disc(-21, -12, 5, LEAF);
      p.disc(-21, -12, 3, SKY);
      p.disc(-21, -12, 2, BLUE_D);
      p.ln(-14, 5, -24, -21, CREAM);
      p.oval(-14, 4, 3, 2, ROSE);
      break;
    case life::Piece::CherryClip:             // two cherries hanging from a clip on the right
      p.ln(16, 1, 12, 12, LEAF_D);
      p.ln(17, 1, 13, 12, LEAF_D);
      p.ln(17, 1, 23, 11, LEAF_D);
      p.ln(18, 1, 24, 11, LEAF_D);
      p.oval(22, -1, 5, 2, LEAF);
      p.oval(16, 1, 6, 2, PINK_D);
      p.disc(12, 13, 5, CHERRY);
      p.disc(24, 12, 5, CHERRY);
      p.disc(10, 11, 1, WHITE);
      p.disc(22, 10, 1, WHITE);
      break;
    default: break;
  }
}

void pieceBox(life::Piece piece, int hw, int& x0, int& y0, int& x1, int& y1) {
  const uint8_t i = (uint8_t)piece <= life::PIECE_COUNT ? (uint8_t)piece : 0;
  const Box& b = BOX[i];
  x0 = b.x0 * hw / 32 - 2;
  x1 = b.x1 * hw / 32 + 2;
  y0 = (b.y0 + DY) * hw / 32 - 2;
  y1 = (b.y1 + DY) * hw / 32 + 2;
}

namespace {
void drawWorn(lv_event_t* e) {
  if (s_worn == life::Piece::None || s_hw < 4) return;
  DrawCtx dc = draw::ctx(e);
  drawPiece(dc, s_worn, s_ax, s_ay, s_hw);
}
}  // namespace

void build(lv_obj_t* parent) {
  s_obj = draw::obj(parent, 0, 0, 8, 8, drawWorn);
  lv_obj_add_flag(s_obj, LV_OBJ_FLAG_HIDDEN);
}

void setHeadAnchor(HeadAnchorFn fn) { s_anchor = fn; }

void wear(life::Piece piece, uint32_t now, bool pop) {
  if (piece != s_worn) s_dirty = true;
  s_worn = piece;
  s_popping = pop && piece != life::Piece::None;
  s_popAt = now;
  if (s_obj && piece == life::Piece::None) draw::show(s_obj, false);
}

life::Piece worn() { return s_worn; }

void tick(uint32_t now) {
  if (!s_obj) return;
  int x = 0, y = 0, hw = 0;
  if (s_worn == life::Piece::None || !s_anchor || !s_anchor(x, y, hw) || hw < 4) {
    draw::show(s_obj, false);
    return;
  }
  // Pop-on: grow with a little overshoot (0 -> 1.25 -> 1.0) from the loop clock.
  int scale256 = 256;
  if (s_popping) {
    const uint32_t t = now - s_popAt;
    const uint32_t up = POP_MS * 6 / 10;
    if (t >= POP_MS) s_popping = false;
    else if (t < up) scale256 = (int)(320 * t / up);
    else scale256 = 320 - (int)(64 * (t - up) / (POP_MS - up));
  }
  const int ehw = hw * scale256 / 256;
  // The box covers the worn piece's reach (its BOX entry) at this size.
  int x0, y0, x1, y1;
  pieceBox(s_worn, ehw, x0, y0, x1, y1);
  const int bx = x + x0, by = y + y0, bw = x1 - x0 + 1, bh = y1 - y0 + 1;
  const bool changed = s_dirty || bx != lv_obj_get_x(s_obj) || by != lv_obj_get_y(s_obj) ||
                       bw != lv_obj_get_width(s_obj) || bh != lv_obj_get_height(s_obj) || ehw != s_hw ||
                       x != s_ax || y != s_ay;
  s_ax = x; s_ay = y; s_hw = ehw;
  if (changed) {
    lv_obj_set_pos(s_obj, bx, by);       // moving / resizing invalidates the old area too
    // (the explicit invalidate covers a new piece in an unchanged box)
    lv_obj_set_size(s_obj, bw, bh);
    lv_obj_invalidate(s_obj);
    s_dirty = false;
  }
  draw::show(s_obj, true);
}

}  // namespace gift
