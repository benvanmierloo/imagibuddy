#include "memorygame.h"
#include "theme.h"
#include "icons.h"
#include "../core/play.h"
#include "../core/text.h"
#include "../play/tuning.h"
#include "../rig/face_icon.h"
#include "../render/draw.h"

namespace memory_game {
namespace {

using namespace play_tune;

constexpr int N = MEM_COLS * MEM_ROWS;        // 12 cards
constexpr int GAP = 4;
constexpr int GRID_X = (320 - (MEM_COLS * MEM_CARD_W + (MEM_COLS - 1) * GAP)) / 2;
constexpr int GRID_Y = 48;                    // under the 44 px header (the close control sits top right)
constexpr int FACE_BOX = 46;
constexpr uint32_t ADMIRE_MS = 900;           // the last pair stays up a moment before the board closes

enum : uint8_t { DOWN, UP, MATCHED };

lv_obj_t*  s_panel = nullptr;
lv_obj_t*  s_board = nullptr;                 // all the cards: one custom-draw object
int        s_cards = 0;                       // cards on the board (two per animal)
uint8_t    s_kind[N];                         // index into s_sets
uint8_t    s_state[N];
const PartSet* s_sets[MEM_PAIRS];
int        s_nSets = 0;
int        s_first = -1, s_second = -1;       // the face-up cards of the current try
uint32_t   s_turnBackAt = 0;                  // 0 = none pending
uint32_t   s_doneAt = 0;
int        s_pairs = 0;
bool       s_active = false;
uint32_t   s_now = 0;

// Card i in screen coordinates (the panel sits at 0,0).
lv_area_t cardArea(int i) {
  const int32_t x = GRID_X + (i % MEM_COLS) * (MEM_CARD_W + GAP), y = GRID_Y + (i / MEM_COLS) * (MEM_CARD_H + GAP);
  return {x, y, x + MEM_CARD_W - 1, y + MEM_CARD_H - 1};
}

void setState(int i, uint8_t st) {
  s_state[i] = st;
  const lv_area_t a = cardArea(i);
  lv_obj_invalidate_area(s_board, &a);
}

void star(lv_layer_t* layer, int32_t x, int32_t y) {
  lv_draw_image_dsc_t d;
  lv_draw_image_dsc_init(&d);
  d.src = &icon_p_star;
  const lv_area_t a = {x, y, x + icon_p_star.header.w - 1, y + icon_p_star.header.h - 1};
  d.image_area = a;
  lv_draw_image(layer, &d, &a);
}

// Every card from its state. Nothing is built per card: turning cards up takes no heap, so a long game
// can't run the board out of memory (twelve faces of image objects took ~20 KB, all there was).
void boardDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  const int32_t sw = icon_p_star.header.w, sh = icon_p_star.header.h;
  for (int i = 0; i < s_cards; i++) {
    const lv_area_t a = cardArea(i);
    if (!draw::visible(dc, a.x1, a.y1, MEM_CARD_W, MEM_CARD_H)) continue;
    const uint8_t st = s_state[i];
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius = 10;
    d.bg_opa = LV_OPA_COVER;
    d.bg_color = theme::col(st == DOWN ? theme::PINK_DEEP : st == UP ? theme::WHITE : theme::MINT);
    d.border_width = 2;
    d.border_opa = LV_OPA_COVER;
    d.border_color = theme::col(st == DOWN ? theme::PINK_SHADOW : st == UP ? theme::PINK : theme::MINT_DEEP);
    lv_draw_rect(dc.layer, &d, &a);
    if (st == DOWN) {                                           // the card back: one star
      star(dc.layer, a.x1 + (MEM_CARD_W - sw) / 2, a.y1 + (MEM_CARD_H - sh) / 2);
      continue;
    }
    drawFace(dc.layer, s_sets[s_kind[i]], a.x1 + (MEM_CARD_W - FACE_BOX) / 2, a.y1 + (MEM_CARD_H - FACE_BOX) / 2, FACE_BOX);
    if (st == MATCHED) star(dc.layer, a.x2 - 2 - 3 - sw + 1, a.y1 + 2 + 3);   // the sparkle: in the corner, inside the border
  }
}

void tapCard(int i) {
  if (!s_active) return;
  if (s_turnBackAt || s_state[i] != DOWN || s_doneAt) return;   // a mismatch is showing: taps are ignored
  setState(i, UP);
  if (s_first < 0) { s_first = i; return; }
  s_second = i;
  if (s_kind[s_first] == s_kind[s_second]) {
    setState(s_first, MATCHED);
    setState(s_second, MATCHED);
    s_pairs++;
    s_first = s_second = -1;
    if (s_pairs >= s_nSets) s_doneAt = s_now + ADMIRE_MS;
  } else {
    s_turnBackAt = s_now + MEM_MISMATCH_MS;
  }
}

void onBoard(lv_event_t*) {
  lv_indev_t* in = lv_indev_active();
  if (!in) return;
  lv_point_t p;
  lv_indev_get_point(in, &p);
  for (int i = 0; i < s_cards; i++) {
    const lv_area_t a = cardArea(i);
    if (p.x >= a.x1 && p.x <= a.x2 && p.y >= a.y1 && p.y <= a.y2) { tapCard(i); return; }   // the gaps do nothing
  }
}

}  // namespace

void start(lv_obj_t* screen, const PartSet* const* sets, int nSets, uint32_t now, uint32_t seed) {
  if (s_panel) stop();
  if (nSets <= 0) return;
  uint8_t pick[16];
  const int total = nSets > 16 ? 16 : nSets;
  for (int i = 0; i < total; i++) pick[i] = (uint8_t)i;
  play::shuffle(pick, total, seed);
  s_nSets = total < MEM_PAIRS ? total : MEM_PAIRS;
  for (int i = 0; i < s_nSets; i++) s_sets[i] = sets[pick[i]];
  s_cards = s_nSets * 2;
  for (int i = 0; i < s_cards; i++) { s_kind[i] = (uint8_t)(i / 2); s_state[i] = DOWN; }
  play::shuffle(s_kind, s_cards, seed * 2654435761u + 7);

  s_panel = draw::obj(screen, 0, 0, 320, 240);
  lv_obj_add_flag(s_panel, LV_OBJ_FLAG_CLICKABLE);              // absorbs taps on the scene underneath
  lv_obj_add_style(s_panel, &theme::pickerPanel, 0);
  lv_obj_t* title = lv_label_create(s_panel);
  lv_obj_set_style_text_font(title, theme::font20(), 0);
  lv_label_set_text(title, tr(TextId::PlayMemory));
  lv_obj_set_pos(title, 12, 12);
  s_board = draw::obj(s_panel, GRID_X, GRID_Y, MEM_COLS * MEM_CARD_W + (MEM_COLS - 1) * GAP,
                      MEM_ROWS * MEM_CARD_H + (MEM_ROWS - 1) * GAP, boardDraw);
  lv_obj_add_flag(s_board, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s_board, onBoard, LV_EVENT_PRESSED, nullptr);
  s_first = s_second = -1;
  s_turnBackAt = s_doneAt = 0;
  s_pairs = 0;
  s_now = now;
  s_active = true;
}

bool tick(uint32_t now) {
  if (!s_active) return false;
  s_now = now;
  if (s_turnBackAt && (int32_t)(now - s_turnBackAt) >= 0) {
    s_turnBackAt = 0;
    if (s_first >= 0) setState(s_first, DOWN);
    if (s_second >= 0) setState(s_second, DOWN);
    s_first = s_second = -1;
  }
  return s_doneAt && (int32_t)(now - s_doneAt) >= 0;
}

void stop() {
  s_active = false;
  if (s_panel) lv_obj_delete(s_panel);
  s_panel = s_board = nullptr;
  s_first = s_second = -1;
  s_turnBackAt = 0;
}

#if defined(SIM_DEBUG) || defined(DEBUG_KEYS)
void debugTap(int idx) {
  if (idx >= 0 && idx < s_cards) tapCard(idx);
}
void debugSolve(int pairs) {
  for (int k = 0; k < pairs && k < s_nSets; k++)
    for (int i = 0; i < s_cards; i++) if (s_kind[i] == k) debugTap(i);
}
#endif

int pairsFound() { return s_pairs; }
bool complete() { return s_nSets > 0 && s_pairs >= s_nSets; }
bool active() { return s_active; }

}  // namespace memory_game
