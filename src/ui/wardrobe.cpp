#include "ui/wardrobe.h"

#include <stdio.h>

#include "render/draw.h"
#include "ui/gift.h"
#include "ui/icons.h"
#include "ui/taps.h"
#include "ui/theme.h"

namespace wardrobe {

namespace {
// The life day a pet turns grown-up (baby 1-2, kid 3-4, teen 5-6, grown 7+): the "dag 7" tile.
constexpr uint32_t GROWN_DAY = life::DAYS_PER_STAGE * ((uint32_t)life::Stage::Grown - 1) + 1;
// The style an other-style accessory (Tiara..Chef) belongs to: the piece's offset from the tiara, from sparkly.
life::Style styleOf(life::Piece p) { return (life::Style)((uint8_t)p - (uint8_t)life::Piece::Tiara + (uint8_t)life::Style::Sparkly); }
}  // namespace

int tilesFor(uint8_t gifts, life::Style own, const life::WardrobeRec& w, Tile out[MAX_TILES]) {
  int n = 0;
  out[n++] = Tile{TileKind::Nothing, life::Piece::None, 0};
  life::Piece owned[life::PIECE_COUNT];
  const uint8_t k = life::piecesOwned(gifts, w, owned);
  for (uint8_t i = 0; i < k && n < MAX_TILES; i++) out[n++] = Tile{TileKind::Piece, owned[i], 0};
  for (uint8_t m = 1; m <= life::MILESTONES && n < MAX_TILES; m++)   // the milestone pieces still to come
    if (!(w.msPieces & (1u << (m - 1)))) out[n++] = Tile{TileKind::Milestone, life::milestonePiece(m), m};
  const uint8_t ideas = life::ideaPieces(w.ideasDone);
  if (ideas < life::IDEA_PIECES_MAX && n < MAX_TILES)                // the next idea piece, while there is one
    out[n++] = Tile{TileKind::Idea, (life::Piece)((uint8_t)life::Piece::SunHat + ideas),
                    (uint8_t)(w.ideasDone % life::IDEAS_PER_PIECE)};
  if (own >= life::Style::Sparkly && own <= life::Style::Foodie) {     // a grown-up: the other styles' accessories to earn
    for (uint8_t i = 0; i < 4 && n < MAX_TILES; i++) {
      if (i == (uint8_t)own - 1 || (w.styleGifts & (1u << i))) continue;   // its own comes from the party; earned = an owned piece
      out[n++] = Tile{TileKind::Practice, (life::Piece)((uint8_t)life::Piece::Tiara + i), w.styleCount[i]};
    }
  } else if (n < MAX_TILES) {
    out[n++] = Tile{TileKind::Grown, life::Piece::None, (uint8_t)GROWN_DAY};   // all three, until it is grown up
  }
  return n;
}

namespace {

constexpr int SCR_W = 320, SCR_H = 240;
// The panel: the lower part of the screen, so the pet's head (and the piece on it) stays in view above.
// Two rows of four tiles, then a right-hand column with the close button (top) and the next arrow (bottom).
constexpr int PANEL_Y = 136, PAD = 4, GAP = 4;
constexpr int TILE_W = 60, TILE_H = 46;                   // >= 44 px each way: a child's finger
constexpr int ROW_Y0 = PANEL_Y + PAD, ROW_Y1 = ROW_Y0 + TILE_H + GAP;
constexpr int COL_X0 = PAD;
constexpr int SIDE_X = COL_X0 + 4 * (TILE_W + GAP) + 2, SIDE_W = SCR_W - PAD - SIDE_X;
constexpr int PIECE_FIT_W = TILE_W - 8, PIECE_FIT_H = TILE_H - 8, PIECE_HW_MAX = 48;
constexpr uint32_t LOCKED_BG = 0xe6e1ee, LOCKED_INK = 0x948ca4, DOT_EMPTY = 0xffffff;
constexpr int ICON_Y = 6, BAR_W = 40, BAR_H = 6;        // a care tile: its 20 px picture near the top, the bar on the idea dots' row
constexpr uint32_t WIGGLE_MS = 300;

lv_obj_t* s_root = nullptr;             // full screen, transparent, absorbs taps
lv_obj_t* s_tile[PER_PAGE];
lv_obj_t* s_mark[PER_PAGE];             // the big "?" of a locked tile
lv_obj_t* s_day[PER_PAGE];              // "dag 30"
lv_obj_t* s_icon[PER_PAGE];             // a care tile's picture, made the first time a page needs it
lv_obj_t* s_next = nullptr;
Tile s_tiles[MAX_TILES];
int s_n = 0, s_page = 0;
int s_tileX[PER_PAGE];
life::Piece s_worn = life::Piece::None;
const char* s_dayFmt = "%lu";
ChooseCb s_choose = nullptr;
CloseCb s_close = nullptr;
int s_wigSlot = -1;                     // the wiggling tile (slot on the page), -1 = none
bool s_wigPending = false;              // a tap asked; tick() starts it on the loop clock
uint32_t s_wigAt = 0;
int s_wigDx = 0;

uint16_t c565(uint32_t hex) { return lv_color_to_u16(theme::col(hex)); }
bool locked(const Tile& t) {
  return t.kind == TileKind::Milestone || t.kind == TileKind::Idea || t.kind == TileKind::Practice || t.kind == TileKind::Grown;
}
// The care that earns an accessory, as its button draws it: a bath, play, a book, a snack.
const lv_image_dsc_t* careIcon(life::Piece p) {
  switch (p) {
    case life::Piece::Tiara:     return &icon_soap;
    case life::Piece::Sweatband: return &icon_ball;
    case life::Piece::Nightcap:  return &icon_book;
    case life::Piece::Chef:      return &icon_treat;
    default:                     return nullptr;
  }
}
bool isWorn(const Tile& t) {
  return (t.kind == TileKind::Nothing && s_worn == life::Piece::None) || (t.kind == TileKind::Piece && t.piece == s_worn);
}
const Tile* tileAt(int slot) {
  const int i = s_page * PER_PAGE + slot;
  return slot >= 0 && slot < PER_PAGE && i < s_n ? &s_tiles[i] : nullptr;
}

// The tile's picture: the piece centred in the tile and scaled to fit (its own head half-width), "nothing"
// as a struck-through ring, the idea tile's seven dots, a care tile's progress bar (its picture is an image
// child). Every primitive is culled (draw:: helpers).
void artDraw(lv_event_t* e) {
  const Tile* t = tileAt((int)(intptr_t)lv_event_get_user_data(e));
  if (!t) return;
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  const int cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;
  switch (t->kind) {
    case TileKind::Piece: {
      int x0, y0, x1, y1;
      gift::pieceBox(t->piece, 32, x0, y0, x1, y1);   // the reach at hw 32, to fit the tile
      int hw = PIECE_HW_MAX;
      if (x1 > x0 && hw > 32 * PIECE_FIT_W / (x1 - x0)) hw = 32 * PIECE_FIT_W / (x1 - x0);
      if (y1 > y0 && hw > 32 * PIECE_FIT_H / (y1 - y0)) hw = 32 * PIECE_FIT_H / (y1 - y0);
      gift::pieceBox(t->piece, hw, x0, y0, x1, y1);
      gift::drawPiece(dc, t->piece, cx - (x0 + x1) / 2, cy - (y0 + y1) / 2, hw);
      break;
    }
    case TileKind::Nothing: {
      const uint16_t ink = c565(theme::PINK_DEEP);
      for (int r = 14; r >= 12; r--) draw::circle(dc, cx, cy, r, ink);
      for (int d = -1; d <= 1; d++) draw::line(dc, cx - 9 + d, cy - 9, cx + 9 + d, cy + 9, ink);
      break;
    }
    case TileKind::Idea: {
      const uint16_t on = c565(theme::PINK_DEEP), off = c565(DOT_EMPTY), rim = c565(LOCKED_INK);
      const int step = 7, x0 = cx - (IDEA_DOTS - 1) * step / 2, y = a.y2 - 8;
      for (int i = 0; i < IDEA_DOTS; i++) {
        draw::fillCircle(dc, x0 + i * step, y, 2, i < t->value ? on : off);
        if (i >= t->value) draw::circle(dc, x0 + i * step, y, 2, rim);
      }
      break;
    }
    case TileKind::Practice: {          // white track in a grey rim with rounded ends, filled in pink as far as the count has come
      const int need = life::practiceNeed(styleOf(t->piece));
      const int count = t->value < need ? t->value : need;
      const int x0 = cx - BAR_W / 2, y0 = a.y2 - 11, inner = BAR_W - 2;
      const uint16_t rim = c565(LOCKED_INK);
      draw::fillRect(dc, x0 + 1, y0, inner, BAR_H, rim);
      draw::fillRect(dc, x0, y0 + 1, BAR_W, BAR_H - 2, rim);
      draw::fillRect(dc, x0 + 1, y0 + 1, inner, BAR_H - 2, c565(DOT_EMPTY));
      int fill = need > 0 ? inner * count / need : 0;
      if (count > 0 && fill < 1) fill = 1;                          // a first bath shows
      if (fill > 0) draw::fillRect(dc, x0 + 1, y0 + 1, fill, BAR_H - 2, c565(theme::PINK_DEEP));
      break;
    }
    case TileKind::Milestone:
    case TileKind::Grown: break;       // "?" and the day are labels
  }
}

void markWorn() {
  for (int slot = 0; slot < PER_PAGE; slot++) {
    const Tile* t = tileAt(slot);
    lv_obj_set_style_border_width(s_tile[slot], t && isWorn(*t) ? 3 : 0, 0);
  }
}

void fillPage(int page) {
  s_page = page;
  char buf[24];
  for (int slot = 0; slot < PER_PAGE; slot++) {
    const Tile* t = tileAt(slot);
    draw::show(s_tile[slot], t != nullptr);
    if (!t) continue;
    lv_obj_set_x(s_tile[slot], s_tileX[slot]);
    lv_obj_set_style_bg_color(s_tile[slot], theme::col(locked(*t) ? LOCKED_BG : theme::PINK), 0);
    const bool care = t->kind == TileKind::Practice, dayTile = t->kind == TileKind::Milestone || t->kind == TileKind::Grown;
    draw::show(s_mark[slot], locked(*t) && !care);
    lv_obj_align(s_mark[slot], LV_ALIGN_CENTER, 0, t->kind == TileKind::Idea ? -6 : -7);
    draw::show(s_day[slot], dayTile);
    if (dayTile) {
      snprintf(buf, sizeof(buf), s_dayFmt, (unsigned long)(t->kind == TileKind::Grown ? t->value : life::milestoneDay(t->value)));
      lv_label_set_text(s_day[slot], buf);
    }
    const lv_image_dsc_t* icon = care ? careIcon(t->piece) : nullptr;
    if (icon && !s_icon[slot]) {        // made when a page first needs one: a kid or a grown-up with everything earned has none
      s_icon[slot] = lv_image_create(s_tile[slot]);
      lv_obj_set_clickable(s_icon[slot], false);   // a tap on the picture is a tap on the tile
      lv_obj_align(s_icon[slot], LV_ALIGN_TOP_MID, 0, ICON_Y);
    }
    if (s_icon[slot]) {
      draw::show(s_icon[slot], icon != nullptr);
      if (icon) lv_image_set_src(s_icon[slot], icon);
    }
    lv_obj_invalidate(s_tile[slot]);
  }
  markWorn();
  s_wigSlot = -1;
  s_wigPending = false;
  s_wigDx = 0;
  draw::show(s_next, pages() > 1);
}

void onTile(lv_event_t* e) {
  const int slot = (int)(intptr_t)lv_event_get_user_data(e);
  const Tile* t = tileAt(slot);
  if (!t) return;
  if (locked(*t)) {                     // not yet: only a wiggle
    if (s_wigSlot >= 0 && s_wigSlot != slot) { lv_obj_set_x(s_tile[s_wigSlot], s_tileX[s_wigSlot]); s_wigDx = 0; }
    s_wigSlot = slot;
    s_wigPending = true;
    return;
  }
  const life::Piece p = t->kind == TileKind::Piece ? t->piece : life::Piece::None;
  s_worn = p;
  markWorn();
  if (s_choose) s_choose(p);
}

void onNext(lv_event_t*) { if (s_root) fillPage((s_page + 1) % pages()); }
void onClose(lv_event_t*) { if (s_close) s_close(); }

// The close button's cross and the next button's arrow (Fredoka has no arrow glyph), white on pink-deep.
void crossDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  const int cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2, r = 8;
  for (int d = -1; d <= 1; d++) {
    draw::line(dc, cx - r + d, cy - r, cx + r + d, cy + r, 0xFFFF);
    draw::line(dc, cx + r + d, cy - r, cx - r + d, cy + r, 0xFFFF);
  }
}
void arrowDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  const int cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;
  draw::fillTriangle(dc, cx - 6, cy - 10, cx + 8, cy, cx - 6, cy + 10, 0xFFFF);
}

lv_obj_t* sideButton(int y, lv_event_cb_t cb, lv_event_cb_t drawCb) {
  lv_obj_t* b = draw::obj(s_root, SIDE_X, y, SIDE_W, TILE_H);
  lv_obj_add_style(b, &theme::pickerButton, 0);
  lv_obj_add_style(b, &theme::pickerButtonPressed, LV_STATE_PRESSED);
  lv_obj_set_clickable(b, true);
  taps::onTap(b, cb);
  lv_obj_t* glyph = draw::obj(b, 0, 0, SIDE_W, TILE_H, drawCb);
  lv_obj_set_clickable(glyph, false);
  return b;
}

}  // namespace

void open(uint8_t gifts, life::Style own, const life::WardrobeRec& w, life::Piece worn, const char* dayFmt, ChooseCb choose, CloseCb close) {
  if (s_root) return;
  s_n = tilesFor(gifts, own, w, s_tiles);
  s_worn = worn;
  s_dayFmt = dayFmt ? dayFmt : "%lu";
  s_choose = choose;
  s_close = close;

  s_root = draw::obj(lv_layer_top(), 0, 0, SCR_W, SCR_H);
  lv_obj_set_clickable(s_root, true);   // absorbs taps: nothing behind it reacts
  lv_obj_t* panel = draw::obj(s_root, 0, PANEL_Y, SCR_W, SCR_H - PANEL_Y + 16);   // +16: the bottom corners below the screen
  lv_obj_add_style(panel, &theme::pickerPanel, 0);
  lv_obj_set_style_radius(panel, 16, 0);

  for (int slot = 0; slot < PER_PAGE; slot++) {
    s_tileX[slot] = COL_X0 + (slot % 4) * (TILE_W + GAP);
    lv_obj_t* t = draw::obj(s_root, s_tileX[slot], slot < 4 ? ROW_Y0 : ROW_Y1, TILE_W, TILE_H);
    lv_obj_add_style(t, &theme::pickerTile, 0);
    lv_obj_set_style_border_color(t, theme::col(theme::PINK_DEEP), 0);
    lv_obj_set_style_border_width(t, 0, 0);
    lv_obj_set_clickable(t, true);
    lv_obj_add_style(t, &theme::pickerTilePressed, LV_STATE_PRESSED);
    taps::onTap(t, onTile, (void*)(intptr_t)slot);
    lv_obj_t* art = draw::obj(t, 0, 0, TILE_W, TILE_H);
    lv_obj_add_event_cb(art, artDraw, LV_EVENT_DRAW_MAIN, (void*)(intptr_t)slot);
    s_icon[slot] = nullptr;
    s_mark[slot] = lv_label_create(t);
    lv_obj_set_style_text_font(s_mark[slot], theme::font20(), 0);
    lv_obj_set_style_text_color(s_mark[slot], theme::col(LOCKED_INK), 0);
    lv_label_set_text(s_mark[slot], "?");
    s_day[slot] = lv_label_create(t);
    lv_obj_set_style_text_font(s_day[slot], theme::font12(), 0);
    lv_obj_set_style_text_color(s_day[slot], theme::col(LOCKED_INK), 0);
    lv_obj_align(s_day[slot], LV_ALIGN_BOTTOM_MID, 0, -3);
    s_tile[slot] = t;
  }
  sideButton(ROW_Y0, onClose, crossDraw);
  s_next = sideButton(ROW_Y1, onNext, arrowDraw);
  fillPage(0);
}

void close() {
  if (s_root) lv_obj_delete_async(s_root);
  s_root = s_next = nullptr;
  for (int i = 0; i < PER_PAGE; i++) s_tile[i] = s_mark[i] = s_day[i] = s_icon[i] = nullptr;
  s_choose = nullptr;
  s_close = nullptr;
  s_wigSlot = -1;
  s_wigPending = false;
}

bool isOpen() { return s_root != nullptr; }

void showPage(int page) {
  if (!s_root || page < 0 || page >= pages()) return;
  fillPage(page);
}

int pages() { return s_n > 0 ? (s_n + PER_PAGE - 1) / PER_PAGE : 1; }
int tileCount() { return s_n; }

void tick(uint32_t now) {
  if (!s_root || s_wigSlot < 0) return;
  if (s_wigPending) { s_wigPending = false; s_wigAt = now ? now : 1; }   // (a tap mid-wiggle restarts it)
  static const int8_t WIGGLE[4] = {-3, 3, -3, 0};   // one per quarter of WIGGLE_MS, whole pixels
  const uint32_t t = now - s_wigAt;
  const int dx = t < WIGGLE_MS ? WIGGLE[t * 4 / WIGGLE_MS] : 0;
  if (dx != s_wigDx) { s_wigDx = dx; lv_obj_set_x(s_tile[s_wigSlot], s_tileX[s_wigSlot] + dx); }
  if (t >= WIGGLE_MS) s_wigSlot = -1;
}

}  // namespace wardrobe
