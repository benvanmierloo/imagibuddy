#include "ui/question.h"

#include "render/draw.h"
#include "ui/taps.h"
#include "ui/theme.h"

namespace question {

namespace {

constexpr int BTN_W = 120, BTN_H = 34, GAP = 16;
uint32_t s_shownAt = 0;       // the question appeared (one question at a time)
bool s_early = false;         // the touch on yes began inside the guard

void onYesPress(lv_event_t*) { s_early = lv_tick_elaps(s_shownAt) < GUARD_MS; }
void onYesTap(lv_event_t* e) {
  if (s_early) return;
  reinterpret_cast<lv_event_cb_t>(lv_event_get_user_data(e))(e);
}

lv_obj_t* button(lv_obj_t* parent, int x, lv_style_t* style, lv_style_t* pressed, const char* text) {
  lv_obj_t* b = draw::obj(parent, x, 0, BTN_W, BTN_H);
  lv_obj_add_style(b, style, 0);
  lv_obj_add_style(b, pressed, LV_STATE_PRESSED);
  lv_obj_set_flag(b, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  return b;
}

}  // namespace

void arm() { s_shownAt = lv_tick_get(); }

void guardedYes(lv_obj_t* yes, lv_event_cb_t cb) {
  lv_obj_add_event_cb(yes, onYesPress, LV_EVENT_PRESSED, nullptr);
  taps::onTap(yes, onYesTap, reinterpret_cast<void*>(cb));
}

lv_obj_t* row(lv_obj_t* parent, const char* noText, const char* yesText, lv_event_cb_t onNo, lv_event_cb_t onYes) {
  lv_obj_t* r = draw::obj(parent, 0, 0, BTN_W * 2 + GAP, BTN_H);
  taps::onTap(button(r, 0, &theme::pickerButton, &theme::pickerButtonPressed, noText), onNo);
  guardedYes(button(r, BTN_W + GAP, &theme::yesButton, &theme::yesButtonPressed, yesText), onYes);
  arm();
  return r;
}

}  // namespace question
