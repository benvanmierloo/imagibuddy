#include "ui/taps.h"

#include "render/draw.h"
#include "ui/theme.h"

namespace taps {

namespace {

tap::ReleaseJudge s_judge;              // there is one finger, so one press at a time
lv_obj_t* s_obj = nullptr;              // the button it is on (nullptr = none)
uint32_t s_tapped = 0;                  // our own event: the counted tap

void look(lv_obj_t* o, bool pressed) {
  if (lv_obj_has_state(o, LV_STATE_PRESSED) == pressed) return;
  if (pressed) lv_obj_add_state(o, LV_STATE_PRESSED); else lv_obj_remove_state(o, LV_STATE_PRESSED);
  lv_obj_invalidate(o);                 // a custom-drawn button has no style that changes with the state
}

// One handler for all codes: a descriptor per code would cost heap on every button. RELEASED without our own
// PRESSED is not a tap: LVGL sends it to a button that the finger was dragged onto from an empty spot.
void onTouch(lv_event_t* e) {
  lv_obj_t* o = lv_event_get_current_target_obj(e);
  lv_point_t p;
  switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED:
      if (!point(p)) return;
      s_obj = o;
      s_judge.press(boxOf(o), p.x, p.y);
      lv_obj_invalidate(o);
      break;
    case LV_EVENT_PRESSING:
      if (s_obj != o || !point(p)) return;
      s_judge.move(p.x, p.y);
      look(o, s_judge.inside());
      break;
    case LV_EVENT_RELEASED:
      if (s_obj != o) return;
      s_obj = nullptr;
      lv_obj_invalidate(o);
      if (s_judge.release()) lv_obj_send_event(o, (lv_event_code_t)s_tapped, nullptr);   // last: it may delete `o`
      break;
    case LV_EVENT_PRESS_LOST:
    case LV_EVENT_DELETE:
      if (s_obj == o) { s_obj = nullptr; s_judge.cancel(); }
      break;
    default: break;
  }
}

void arrowDraw(lv_event_t* e) {
  lv_obj_t* o = lv_event_get_target_obj(e);
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  if (!draw::visible(dc, a.x1, a.y1, BACK_SZ, BACK_SZ)) return;
  const int cx = a.x1 + BACK_SZ / 2, cy = a.y1 + BACK_SZ / 2;
  const bool down = lv_obj_has_state(o, LV_STATE_PRESSED);
  draw::fillCircle(dc, cx, cy, 20, lv_color_to_u16(theme::col(theme::PINK_SHADOW)));
  if (!down) draw::fillCircle(dc, cx, cy, 19, lv_color_to_u16(theme::col(theme::PINK_DEEP)));
  draw::fillTriangle(dc, cx - 12, cy, cx - 1, cy - 10, cx - 1, cy + 10, 0xFFFF);
  draw::fillRect(dc, cx - 2, cy - 3, 13, 7, 0xFFFF);
}

}  // namespace

tap::Box boxOf(lv_obj_t* obj) {
  lv_area_t a;
  lv_obj_get_coords(obj, &a);
  return tap::Box{(int)a.x1, (int)a.y1, (int)a.x2, (int)a.y2};
}

bool point(lv_point_t& p) {
  lv_indev_t* in = lv_indev_active();
  if (!in) return false;
  lv_indev_get_point(in, &p);
  return true;
}

void onTap(lv_obj_t* obj, lv_event_cb_t cb, void* userData) {
  if (!s_tapped) s_tapped = lv_event_register_id();
  lv_obj_add_event_cb(obj, onTouch, LV_EVENT_ALL, nullptr);
  lv_obj_add_event_cb(obj, cb, (lv_event_code_t)s_tapped, userData);
}

lv_obj_t* backArrow(lv_obj_t* parent, int x, int y, lv_event_cb_t cb) {
  lv_obj_t* b = draw::obj(parent, x, y, BACK_SZ, BACK_SZ, arrowDraw);
  lv_obj_set_flag(b, LV_OBJ_FLAG_CLICKABLE, true);
  if (cb) onTap(b, cb);
  return b;
}

}  // namespace taps
