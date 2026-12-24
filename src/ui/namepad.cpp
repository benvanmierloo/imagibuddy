#include "ui/namepad.h"

#include <stdio.h>
#include <string.h>

#include "core/life.h"
#include "core/text.h"
#include "render/draw.h"
#include "ui/question.h"
#include "ui/taps.h"
#include "ui/theme.h"

namespace namepad {

namespace {

constexpr int SCR_W = 320, SCR_H = 240;
constexpr int ASK_Y = 130;       // the question's buttons (OK is at y 196)

// Belgian AZERTY: the familiar school keyboard layout. A letter key is the capital; nameAppend
// normalises the case ("first upper, rest lower").
const char* const LETTERS[] = {"A", "Z", "E", "R", "T", "Y", "U", "I", "O", "P", "\n",
                               "Q", "S", "D", "F", "G", "H", "J", "K", "L", "M", "\n",
                               "W", "X", "C", "V", "B", "N", ""};
// E-acute E-grave E-circumflex E-diaeresis A-grave / C-cedilla I-diaeresis O-diaeresis U-diaeresis.
const char* const ACCENTS[] = {"\xC3\x89", "\xC3\x88", "\xC3\x8A", "\xC3\x8B", "\xC3\x80", "\n",
                               "\xC3\x87", "\xC3\x8F", "\xC3\x96", "\xC3\x9C", ""};

constexpr int KEY_STAY_PX = 20;   // a letter counts while the finger stays this near to where it landed (safer-choices D2)

DoneCb s_done = nullptr;
CancelCb s_cancel = nullptr;
SwitchCb s_switch = nullptr;
lv_obj_t* s_root = nullptr;
lv_obj_t* s_name = nullptr;      // the name label inside the pill
lv_obj_t* s_matrix = nullptr;
lv_obj_t* s_toggleLbl = nullptr;
lv_obj_t* s_ask = nullptr;       // the question over the keyboard (exists only while asked)
tap::ReleaseJudge s_keyJudge;
const char* s_key = nullptr;     // the letter under the finger (nullptr = none)
bool s_repeated = false;         // this touch on delete has already removed letters by being held
char s_buf[life::NAME_BYTES] = {0};
bool s_accents = false;

uint16_t c565(uint32_t hex) { return lv_color_to_u16(theme::col(hex)); }

void refreshName() {
  char t[life::NAME_BYTES + 2];
  strcpy(t, s_buf);
  if (life::nameLetters(s_buf) < life::NAME_MAX_LETTERS) strcat(t, "_");   // the cursor, until the name is full
  lv_label_set_text(s_name, t);
}

void applyMap() {
  lv_buttonmatrix_set_map(s_matrix, s_accents ? ACCENTS : LETTERS);
  lv_label_set_text(s_toggleLbl, s_accents ? tr(TextId::NameAbc) : "\xC3\x89");
  lv_obj_center(s_toggleLbl);
}

// The letter is chosen where the finger lands and typed when it lifts (D2). It is kept here because LVGL drops its
// own selection as soon as the finger crosses the key's border, which the panel's jitter alone can do.
void onKeys(lv_event_t* e) {
  lv_point_t p;
  switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED: {                     // (the matrix's own handler has run: the key is selected)
      const uint32_t id = lv_buttonmatrix_get_selected_button(s_matrix);
      s_key = id == LV_BUTTONMATRIX_BUTTON_NONE || !taps::point(p) ? nullptr : lv_buttonmatrix_get_button_text(s_matrix, id);
      if (!s_key) return;
      const int r = KEY_STAY_PX - tap::MARGIN_PX;   // (the judge adds the margin)
      s_keyJudge.press(tap::Box{(int)p.x - r, (int)p.y - r, (int)p.x + r, (int)p.y + r}, p.x, p.y);
      break;
    }
    case LV_EVENT_PRESSING:
      if (s_key && taps::point(p)) s_keyJudge.move(p.x, p.y);
      break;
    case LV_EVENT_RELEASED: {
      const char* key = s_key;
      s_key = nullptr;
      if (!key || !s_keyJudge.release()) return;
      if (!life::nameAppend(s_buf, key)) return;     // a full name refuses the 9th letter
      refreshName();
      if (s_accents) { s_accents = false; applyMap(); }   // one accent, then back to the letters
      break;
    }
    case LV_EVENT_PRESS_LOST: s_key = nullptr; break;
    default: break;
  }
}

void onToggle(lv_event_t*) { showAccents(!s_accents); }

void backspace() {
  life::nameBackspace(s_buf);
  refreshName();
}
void onDelete(lv_event_t*) { if (!s_repeated) backspace(); }   // the lift after a hold removes nothing more
void onDeleteHold(lv_event_t* e) {
  if (lv_event_get_code(e) == LV_EVENT_PRESSED) { s_repeated = false; return; }
  if (!lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_PRESSED)) return;   // slid off (ui/taps): it stops
  s_repeated = true;
  backspace();
}

void onAskYes(lv_event_t*) { if (s_done) s_done(s_buf); }
void onAskNo(lv_event_t*) {                      // back to the keyboard, the letters still there
  if (s_ask) lv_obj_delete_async(s_ask);
  s_ask = nullptr;
  if (s_switch) s_switch();
}

// "Heet ik L?" (safer-choices D6), an opaque panel over the keyboard, with its buttons well above OK.
void onOk(lv_event_t*) {
  if (s_ask || !life::nameLetters(s_buf)) return;   // an empty name does nothing
  s_ask = draw::obj(s_root, 0, 0, SCR_W, SCR_H);
  lv_obj_set_flag(s_ask, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_add_style(s_ask, &theme::pickerPanel, 0);
  char t[48];
  snprintf(t, sizeof(t), tr(TextId::NameAsk), s_buf);
  lv_obj_t* l = lv_label_create(s_ask);
  lv_obj_set_style_text_font(l, theme::font20(), 0);
  lv_label_set_text(l, t);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 76);
  lv_obj_align(question::row(s_ask, tr(TextId::PickBack), tr(TextId::PickEggYes), onAskNo, onAskYes), LV_ALIGN_TOP_MID, 0, ASK_Y);
  if (s_switch) s_switch();
}

void onCancel(lv_event_t*) { if (s_cancel) s_cancel(); }

// The delete key's glyph (Fredoka has no arrow): a left-pointing tag with an x in it.
void backDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  const int cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;
  const uint16_t w = 0xFFFF, ink = c565(theme::PINK_DEEP);
  draw::fillTriangle(dc, cx - 15, cy, cx - 6, cy - 9, cx - 6, cy + 9, w);
  draw::fillRect(dc, cx - 6, cy - 9, 21, 19, w);
  draw::line(dc, cx - 2, cy - 4, cx + 6, cy + 4, ink);
  draw::line(dc, cx - 1, cy - 4, cx + 7, cy + 4, ink);
  draw::line(dc, cx + 6, cy - 4, cx - 2, cy + 4, ink);
  draw::line(dc, cx + 7, cy - 4, cx - 1, cy + 4, ink);
}

lv_obj_t* barButton(lv_obj_t* parent, int x, int w, lv_style_t* style, lv_style_t* pressed, lv_event_cb_t cb) {
  lv_obj_t* b = draw::obj(parent, x, 196, w, 40);
  lv_obj_add_style(b, style, 0);
  lv_obj_add_style(b, pressed, LV_STATE_PRESSED);
  lv_obj_set_flag(b, LV_OBJ_FLAG_CLICKABLE, true);
  taps::onTap(b, cb);
  return b;
}

}  // namespace

void onSwitch(SwitchCb cb) { s_switch = cb; }

void open(const char* prefill, DoneCb done, CancelCb cancel) {
  if (s_root) return;
  s_done = done;
  s_cancel = cancel;
  s_key = nullptr;
  life::nameFrom(s_buf, prefill);
  s_accents = false;

  s_root = draw::obj(lv_layer_top(), 0, 0, SCR_W, SCR_H);
  lv_obj_set_flag(s_root, LV_OBJ_FLAG_CLICKABLE, true);   // absorbs taps: nothing reaches the care buttons
  lv_obj_add_style(s_root, &theme::pickerPanel, 0);

  lv_obj_t* title = lv_label_create(s_root);
  lv_obj_set_style_text_font(title, theme::font20(), 0);
  lv_label_set_text(title, tr(TextId::NameTitle));
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 3);

  lv_obj_t* pill = draw::obj(s_root, 70, 30, 180, 34);
  lv_obj_add_style(pill, &theme::pickerTile, 0);
  s_name = lv_label_create(pill);
  lv_obj_set_style_text_font(s_name, theme::font20(), 0);
  lv_obj_center(s_name);

  s_matrix = lv_buttonmatrix_create(s_root);
  lv_obj_remove_style_all(s_matrix);
  lv_obj_set_pos(s_matrix, 4, 68);
  lv_obj_set_size(s_matrix, SCR_W - 8, 124);
  lv_obj_set_style_pad_row(s_matrix, 4, 0);
  lv_obj_set_style_pad_column(s_matrix, 4, 0);
  lv_obj_add_style(s_matrix, &theme::keypadKey, LV_PART_ITEMS);
  lv_obj_add_style(s_matrix, &theme::keypadKeyPressed, LV_PART_ITEMS | LV_STATE_PRESSED);
  lv_obj_add_event_cb(s_matrix, onKeys, LV_EVENT_ALL, nullptr);

  // Bottom bar: delete / accents / OK, real buttons so each can have its own colour. Delete and OK are never
  // neighbours: a finger that misses one must not hit the other (safer-choices).
  lv_obj_t* del = barButton(s_root, 6, 96, &theme::pickerButton, &theme::pickerButtonPressed, onDelete);
  lv_obj_add_event_cb(del, onDeleteHold, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(del, onDeleteHold, LV_EVENT_LONG_PRESSED_REPEAT, nullptr);   // hold = keep deleting
  lv_obj_t* tog = barButton(s_root, 108, 96, &theme::pickerButton, &theme::pickerButtonPressed, onToggle);
  s_toggleLbl = lv_label_create(tog);
  lv_obj_set_style_text_font(s_toggleLbl, theme::font20(), 0);
  lv_obj_t* glyph = draw::obj(del, 0, 0, 96, 40, backDraw);
  lv_obj_set_flag(glyph, LV_OBJ_FLAG_CLICKABLE, false);
  lv_obj_t* ok = barButton(s_root, 210, 104, &theme::keypadOk, &theme::yesButtonPressed, onOk);
  lv_obj_t* okl = lv_label_create(ok);
  lv_label_set_text(okl, tr(TextId::NameOk));
  lv_obj_center(okl);
  if (cancel) taps::backArrow(s_root, 4, 4, onCancel);   // renaming: a way out that keeps the old name

  applyMap();
  refreshName();
}

void close() {
  if (s_root) lv_obj_delete_async(s_root);
  s_root = s_name = s_matrix = s_toggleLbl = s_ask = nullptr;
  s_done = nullptr;
  s_cancel = nullptr;
  s_key = nullptr;
}

bool isOpen() { return s_root != nullptr; }

void showAccents(bool on) {
  if (!s_root) return;
  s_accents = on;
  applyMap();
}

const char* text() { return s_buf; }
bool asking() { return s_ask != nullptr; }

void accept() {
  if (!s_root) return;
  if (s_ask) onAskYes(nullptr); else onOk(nullptr);
}

}  // namespace namepad
