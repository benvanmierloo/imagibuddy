#include "ui/pickerbadge.h"

#include "ui/icons.h"

namespace pickerbadge {

const lv_image_dsc_t* icon(herd::Badge b) {
  switch (b) {
    case herd::Badge::Food:     return &icon_bowl;
    case herd::Badge::Drink:    return &icon_drop;
    case herd::Badge::Play:     return &icon_ball;
    case herd::Badge::Clean:    return &icon_soap;
    case herd::Badge::Medicine: return &icon_medicine;
    case herd::Badge::Moon:     return &icon_moon;
    case herd::Badge::House:    return &icon_house;
    default:                    return nullptr;
  }
}

lv_obj_t* add(lv_obj_t* tile, herd::Badge b) {
  const lv_image_dsc_t* src = icon(b);
  if (!tile || !src) return nullptr;
  lv_obj_t* img = lv_image_create(tile);
  lv_image_set_src(img, src);
  lv_obj_set_clickable(img, false);   // a tap on the badge is a tap on the tile
  // An aligned child sits inside the tile's border (the active tile's 3 px ring), which would push the badge
  // 3 px further onto the face there only: offset by the border so it sits in the true corner on every tile.
  const int32_t bw = lv_obj_get_style_border_width(tile, LV_PART_MAIN);
  lv_obj_align(img, LV_ALIGN_TOP_RIGHT, bw, -bw);
  return img;
}

}  // namespace pickerbadge
