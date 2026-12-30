#include "face_icon.h"

namespace {

// Back to front, like the rig's slots (S_EAR_L .. S_MOUTH).
const int FACE_ROLES[] = {R_EAR_L, R_EAR_R, R_CREST, R_HEAD, R_PUPIL_L, R_PUPIL_R, R_MOUTH_SMILE};
const int FACE_N = sizeof(FACE_ROLES) / sizeof(FACE_ROLES[0]);

// Is this part drawn in the still face? Appendages only when they show at rest
// (a tic-only crest stays hidden, as on the rig).
bool inFace(const PartSet* set, int role) {
  const PartDef& p = set->parts[role];
  if (!p.img) return false;
  if (role == R_EAR_L || role == R_EAR_R || role == R_CREST) return p.atRest != 0;
  return true;
}

// Where the face's parts land in a box x box square: their union in rig space, scaled to fit, centred.
struct Fit { int32_t x0, y0, scale, ox, oy; };

bool fit(const PartSet* set, int32_t box, Fit& f) {
  if (!set || !set->parts[R_HEAD].img || box <= 0) return false;
  int32_t x0 = INT32_MAX, y0 = INT32_MAX, x1 = INT32_MIN, y1 = INT32_MIN;
  for (int i = 0; i < FACE_N; i++) {
    if (!inFace(set, FACE_ROLES[i])) continue;
    const PartDef& p = set->parts[FACE_ROLES[i]];
    if (p.x < x0) x0 = p.x;
    if (p.y < y0) y0 = p.y;
    if (p.x + p.w > x1) x1 = p.x + p.w;
    if (p.y + p.h > y1) y1 = p.y + p.h;
  }
  const int32_t uw = x1 - x0, uh = y1 - y0;
  const int32_t big = uw > uh ? uw : uh;
  int32_t scale = big > box ? (int32_t)(256 * box / big) : 256;   // fit; never up
  if (scale < 1) scale = 1;
  f = {x0, y0, scale, (box - uw * scale / 256) / 2, (box - uh * scale / 256) / 2};
  return true;
}

void iconDraw(lv_event_t* e) {
  lv_obj_t* o = lv_event_get_target_obj(e);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  drawFace(lv_event_get_layer(e), static_cast<const PartSet*>(lv_event_get_user_data(e)), a.x1, a.y1, lv_area_get_width(&a));
}

}  // namespace

void drawFace(lv_layer_t* layer, const PartSet* set, int32_t x, int32_t y, int32_t box) {
  Fit f;
  if (!fit(set, box, f)) return;
  for (int i = 0; i < FACE_N; i++) {
    if (!inFace(set, FACE_ROLES[i])) continue;
    const PartDef& p = set->parts[FACE_ROLES[i]];
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = p.img;
    d.pivot.x = d.pivot.y = 0;     // scale from the top-left, like the rig
    d.scale_x = d.scale_y = f.scale;
    d.antialias = 1;
    const int32_t px = x + f.ox + (p.x - f.x0) * f.scale / 256, py = y + f.oy + (p.y - f.y0) * f.scale / 256;
    const lv_area_t a = {px, py, px + p.img->header.w - 1, py + p.img->header.h - 1};
    d.image_area = a;
    lv_draw_image(layer, &d, &a);
  }
}

lv_obj_t* buildFaceIcon(lv_obj_t* parent, const PartSet* set, int32_t box) {
  if (!set || !set->parts[R_HEAD].img || box <= 0) return nullptr;
  lv_obj_t* c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_size(c, box, box);
  lv_obj_set_clickable(c, false);
  lv_obj_set_scrollable(c, false);
  lv_obj_add_event_cb(c, iconDraw, LV_EVENT_DRAW_MAIN, const_cast<PartSet*>(set));
  return c;
}
