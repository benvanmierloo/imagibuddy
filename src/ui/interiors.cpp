#include "ui/interiors.h"

#include <stdint.h>

#include "render/draw.h"
#include "ui.h"
#include "ui/rooms.h"
#include "ui/theme.h"
#if __has_include("src/core/lv_obj_event_private.h")
#include "src/core/lv_obj_event_private.h"   // lv_cover_check_info_t: the backdrop claims its area
#define BACKDROP_COVERS 1
#endif

namespace interiors {

namespace {

constexpr int W = 320, H = 240;
// The wall stands above this line and the floor below it. It is the top of the poop boxes (ui::POOP_Y[0] - 15), so
// everything that stands against the wall ends here and never reaches a poop; the pet's feet stand on the floor.
constexpr int FLOOR_Y = 147;
constexpr int BASEBOARD = 6;

// --- where things may stand (design D4: furniture clear of the pet's area, the tabs, the bars and the poop) ---
struct Box { int x, y, w, h; };
constexpr bool hits(Box a, Box b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }

constexpr Box TAB_L{0, rooms::TAB_Y, rooms::TAB_W, rooms::TAB_H};
constexpr Box TAB_R{W - rooms::TAB_W, rooms::TAB_Y, rooms::TAB_W, rooms::TAB_H};
constexpr Box POOP_L{ui::POOP_X[0] - 13, ui::POOP_Y[0] - 15, ui::POOP_W, ui::POOP_Y[1] - ui::POOP_Y[0] + ui::POOP_H};
constexpr Box POOP_R{ui::POOP_X[2] - 13, ui::POOP_Y[2] - 15, ui::POOP_W, ui::POOP_Y[3] - ui::POOP_Y[2] + ui::POOP_H};
constexpr Box TOP_BAR{0, 0, W, 36};        // the top bar (0-26) and the dots row (y 26-33)
constexpr Box ACTION_BAR{0, 196, W, 44};
constexpr Box PET{85, 34, 150, 160};       // every animal's footprint (species.h geom) lies inside this

constexpr bool clearOfChrome(Box b) {
  return !hits(b, TAB_L) && !hits(b, TAB_R) && !hits(b, POOP_L) && !hits(b, POOP_R) && !hits(b, TOP_BAR) && !hits(b, ACTION_BAR);
}
constexpr bool onWall(Box b) { return clearOfChrome(b) && !hits(b, PET); }   // beside the pet
constexpr bool behindPet(Box b) { return clearOfChrome(b); }                 // low pieces the pet stands in front of

// Windows: a 44 x 56 frame and a sill, top y 38 (below the dots), at the left or the right of the pet.
constexpr int WIN_Y = 38, WIN_W = 44, WIN_H = 56, WIN_LX = 36, WIN_RX = 240;
constexpr Box WIN_L{WIN_LX - 2, WIN_Y, WIN_W + 4, WIN_H + 4}, WIN_R{WIN_RX - 2, WIN_Y, WIN_W + 4, WIN_H + 4};
// Bedroom
constexpr Box SHELF{246, 54, 58, 32};      // a shelf with books and a plant; ends at y 85, just above the right tab
constexpr Box BED{68, 78, 182, 91};        // headboard, body and legs
constexpr Box RUG_BED{92, 177, 137, 19};
// Bathroom
constexpr Box CABINET{36, 40, 44, 56};     // a mirror cabinet on the wall
constexpr Box TUB{80, 84, 160, 71};        // tub, feet, faucet and foam
constexpr Box MAT{108, 178, 105, 17};
// Kitchen
constexpr Box TABLE{34, 99, 50, 48};       // table and fruit bowl
constexpr Box FRIDGE{240, 60, 44, 87};
// Games corner
constexpr Box TOYBOX{32, 110, 52, 37};
constexpr Box BALL{247, 128, 19, 19};
constexpr Box BLOCKS{268, 115, 18, 32};
constexpr Box RUG_PLAY{86, 177, 149, 19};

static_assert(onWall(WIN_L) && onWall(WIN_R), "windows stand beside the pet, clear of the tabs");
static_assert(onWall(SHELF) && onWall(CABINET) && onWall(TABLE) && onWall(FRIDGE), "wall furniture beside the pet");
static_assert(onWall(TOYBOX) && onWall(BALL) && onWall(BLOCKS), "toys beside the pet");
static_assert(behindPet(BED) && behindPet(TUB), "the bed and tub sit behind the pet, clear of tabs, poop and bars");
static_assert(behindPet(RUG_BED) && behindPet(MAT) && behindPet(RUG_PLAY), "rugs lie under the pet, above the action bar");
static_assert(BED.y + BED.h <= 196 && TUB.y + TUB.h <= 196, "low pieces end above the action bar");
static_assert(FLOOR_Y == ui::POOP_Y[0] - 15, "the floor line is the top of the poop boxes");
static_assert(WIN_Y >= TOP_BAR.h, "windows start below the top bar and the dots");

// --- palette: the candy day colours, and the same mixed toward the theme's night navy ---
// Walls and floors per room (indexed by rooms::Room; the Grove has no backdrop here).
struct Look { uint32_t wall, wallLo, floor, floorLo; };
constexpr Look LOOK[rooms::COUNT] = {
    {theme::LAVENDER, 0xd9c6f7, 0xeed0a4, 0xd8b07c},    // Bedroom: lavender walls, wood floor
    {theme::SKY_CANDY, 0xa9d3ee, 0xf3fbff, 0xc3dcee},   // Bathroom: pale blue walls, white tiles
    {0, 0, 0, 0},                                       // (Grove)
    {theme::PEACH, 0xf0bf90, 0xfff1de, 0xffd3a3},       // Kitchen: peach walls, cream and peach checker
    {theme::PLAY_PINK, 0xf5b0d2, theme::MINT, 0xa6e3bc},  // Games corner: pink walls, mint mat floor
};

enum Furn : uint8_t { FRAME, WOOD, WOOD_LO, PINK, PINK_DEEP, MINT, SUN, BLUE, RED, GREEN, ORANGE, CHROME, MIRROR, TILE,
                      LILAC, LILAC_LO, SHINE, FURN_COUNT };
constexpr uint32_t FURN[FURN_COUNT] = {
    theme::CREAM, 0xd9a066, 0xa8713b, 0xffa6d0, theme::PINK_DEEP, 0x7fd9a3, theme::SUN, 0x6cb4f0, 0xf0505a, theme::METER_OK,
    0xff9a3c, 0xc9d6e2, 0xe4f6ff, 0xe9f8ff, 0xc7b2f2, 0xe0d3ff, 0xffffff};

constexpr int NIGHT_SURFACE = 150;   // of 255 toward theme::NAVY: walls and floors sink furthest ...
constexpr int NIGHT_FURNITURE = 105; // ... the furniture less, so it still reads against them

struct Surf { uint16_t wall, wallLo, floor, floorLo; };
Surf s_surf[rooms::COUNT];
uint16_t s_f[FURN_COUNT];
int8_t s_palNight = -1;   // which variant s_surf / s_f hold (-1: none yet)

uint16_t rgb565(uint32_t hex) {
  return (uint16_t)((((hex >> 16) & 0xFF) >> 3) << 11 | (((hex >> 8) & 0xFF) >> 2) << 5 | ((hex & 0xFF) >> 3));
}
uint16_t tint(uint32_t hex, bool night, int amt) {
  if (!night) return rgb565(hex);
  uint32_t out = 0;
  for (int s = 16; s >= 0; s -= 8) {
    const int a = (int)((hex >> s) & 0xFF), b = (int)((theme::NAVY >> s) & 0xFF);
    out |= (uint32_t)((a * (255 - amt) + b * amt) / 255) << s;
  }
  return rgb565(out);
}
void paletteFor(bool night) {
  for (int r = 0; r < rooms::COUNT; r++) {
    s_surf[r] = {tint(LOOK[r].wall, night, NIGHT_SURFACE), tint(LOOK[r].wallLo, night, NIGHT_SURFACE),
                 tint(LOOK[r].floor, night, NIGHT_SURFACE), tint(LOOK[r].floorLo, night, NIGHT_SURFACE)};
  }
  for (int i = 0; i < FURN_COUNT; i++) s_f[i] = tint(FURN[i], night, NIGHT_FURNITURE);
  s_palNight = night ? 1 : 0;
}

// --- drawing: a pen at the object's top-left, so the callback is position-independent ---
struct Pen {
  DrawCtx& dc;
  int ox, oy;
  bool vis(Box b) const { return draw::visible(dc, ox + b.x, oy + b.y, b.w, b.h); }
  void rect(int x, int y, int w, int h, uint16_t c) const { draw::fillRect(dc, ox + x, oy + y, w, h, c); }
  // a rect with 2 px chamfered corners (two rects: both take the direct-fill path)
  void box(int x, int y, int w, int h, uint16_t c) const { rect(x + 2, y, w - 4, h, c); rect(x, y + 2, w, h - 4, c); }
  void disc(int cx, int cy, int r, uint16_t c) const { draw::fillCircle(dc, ox + cx, oy + cy, r, c); }
  void oval(int cx, int cy, int rx, int ry, uint16_t c) const { draw::fillEllipse(dc, ox + cx, oy + cy, rx, ry, c); }
  void line(int x0, int y0, int x1, int y1, uint16_t c) const { draw::line(dc, ox + x0, oy + y0, ox + x1, oy + y1, c); }
};

// Wall, baseboard and floor: all 320 x 240, so the backdrop covers its tile (see the cover check below).
void shell(const Pen& p, int room) {
  const Surf& s = s_surf[room];
  p.rect(0, 0, W, FLOOR_Y, s.wall);
  p.rect(0, FLOOR_Y - BASEBOARD, W, BASEBOARD, s.wallLo);
  p.rect(0, FLOOR_Y, W, H - FLOOR_Y, s.floor);
  p.rect(0, FLOOR_Y, W, 2, s.floorLo);   // the shadow where the wall meets the floor
}

// A window at frame x: the live sky in the glass, the sun by day or the moon (setMoon's shape) and three stars at night
// (none of them under an overcast sky; the same split as the top bar's chrome: dusk and night are "night"), a cross of mullions and a sill.
void window(const Pen& p, int x, bool night) {
  const int y = WIN_Y;
  if (!p.vis({x - 2, y, WIN_W + 4, WIN_H + 4})) return;
  p.box(x, y, WIN_W, WIN_H, s_f[FRAME]);
  p.rect(x + 4, y + 4, WIN_W - 8, WIN_H - 8, SKY_COLOR);
  const int cx = x + 12, cy = y + 15;   // the top-left pane
  if (ui::overcast()) {   // only the grey sky
  } else if (night) {
    drawMoon(p.dc, p.ox + cx, p.oy + cy, 5);
    p.rect(x + 30, y + 10, 1, 1, 0xFFFF);
    p.rect(x + 11, y + 38, 1, 1, 0xFFFF);
    p.rect(x + 31, y + 40, 2, 2, 0xFFFF);
  } else {
    p.disc(cx, cy, 5, 0xFEC0);
    p.disc(cx - 1, cy - 1, 2, 0xFF30);
  }
  p.rect(x + 21, y + 4, 2, WIN_H - 8, s_f[FRAME]);
  p.rect(x + 4, y + 27, WIN_W - 8, 2, s_f[FRAME]);
  p.rect(x - 2, y + WIN_H, WIN_W + 4, 4, s_f[WOOD]);
}

void bedroom(const Pen& p, bool night) {
  const Surf& s = s_surf[rooms::BEDROOM];
  shell(p, rooms::BEDROOM);
  for (int x = 20; x < W; x += 40) p.rect(x, 0, 12, FLOOR_Y - BASEBOARD, s.wallLo);   // wall stripes
  static const int16_t SEAM[3][3] = {{70, 190, 260}, {30, 130, 230}, {90, 170, 290}};
  for (int k = 0; k < 3; k++) {                                                        // floor planks, offset seams
    p.rect(0, FLOOR_Y + 24 + 24 * k, W, 2, s.floorLo);
    for (int j = 0; j < 3; j++) p.rect(SEAM[k][j], FLOOR_Y + 2 + 24 * k, 2, 22, s.floorLo);
  }
  window(p, WIN_LX, night);
  if (p.vis(SHELF)) {                                                                  // shelf: books and a plant
    p.rect(251, 81, 4, 5, s_f[WOOD_LO]);
    p.rect(295, 81, 4, 5, s_f[WOOD_LO]);
    p.rect(246, 76, 58, 5, s_f[WOOD]);
    p.rect(250, 62, 8, 14, s_f[PINK_DEEP]);
    p.rect(258, 58, 7, 18, s_f[SUN]);
    p.rect(265, 64, 9, 12, s_f[MINT]);
    p.rect(284, 66, 12, 10, s_f[WOOD_LO]);
    p.disc(286, 62, 4, s_f[GREEN]);
    p.disc(294, 61, 4, s_f[GREEN]);
    p.disc(290, 58, 4, s_f[GREEN]);
  }
  if (p.vis(RUG_BED)) {
    p.oval(160, 186, 68, 9, s_f[LILAC]);
    p.oval(160, 186, 52, 5, s_f[LILAC_LO]);
  }
  if (p.vis(BED)) {                       // the headboard stands behind the pet; the blanket (story 4) lies over its body
    p.box(92, 84, 136, 63, s_f[WOOD_LO]);
    p.rect(98, 90, 124, 51, s_f[WOOD]);
    p.disc(100, 83, 5, s_f[WOOD_LO]);
    p.disc(220, 83, 5, s_f[WOOD_LO]);
    p.rect(74, 153, 8, 16, s_f[WOOD_LO]);
    p.rect(236, 153, 8, 16, s_f[WOOD_LO]);
    p.box(68, 138, 182, 16, s_f[WOOD_LO]);
    p.box(72, 124, 174, 18, s_f[FRAME]);
    p.box(108, 112, 50, 16, s_f[LILAC_LO]);
    p.box(72, 132, 174, 14, s_f[PINK]);
    p.rect(72, 138, 174, 3, s_f[PINK_DEEP]);
  }
}

void bathroom(const Pen& p, bool night) {
  const Surf& s = s_surf[rooms::BATHROOM];
  shell(p, rooms::BATHROOM);
  p.rect(0, 99, W, 42, s_f[TILE]);                       // wall tiles: a band with grout lines
  p.rect(0, 96, W, 3, s.wallLo);
  for (int x = 0; x < W; x += 21) p.rect(x, 99, 1, 42, s.wallLo);
  p.rect(0, 120, W, 1, s.wallLo);
  for (int x = 0; x < W; x += 40) p.rect(x, FLOOR_Y + 2, 1, H - FLOOR_Y - 2, s.floorLo);   // floor tiles
  for (int k = 0; k < 3; k++) p.rect(0, FLOOR_Y + 24 + 24 * k, W, 1, s.floorLo);
  window(p, WIN_RX, night);
  if (p.vis(CABINET)) {
    p.box(36, 40, 44, 56, s_f[FRAME]);
    p.box(40, 44, 36, 38, s_f[MIRROR]);
    p.line(46, 76, 56, 52, s_f[SHINE]);
    p.line(51, 76, 60, 54, s_f[SHINE]);
    p.rect(40, 85, 36, 7, s_f[CHROME]);
    p.disc(58, 88, 2, s_f[WOOD_LO]);
  }
  if (p.vis(MAT)) {
    p.oval(160, 186, 52, 8, s_f[PINK]);
    p.oval(160, 186, 38, 4, s_f[FRAME]);
  }
  if (p.vis(TUB)) {                                      // the tub stands behind the pet
    p.rect(86, 90, 5, 22, s_f[CHROME]);                  // faucet
    p.rect(86, 90, 18, 5, s_f[CHROME]);
    p.disc(89, 89, 3, s_f[PINK_DEEP]);
    p.box(84, 116, 152, 31, s_f[PINK]);
    p.rect(84, 128, 152, 4, s_f[FRAME]);
    p.box(80, 110, 160, 8, s_f[FRAME]);
    p.disc(96, 150, 4, s_f[CHROME]);
    p.disc(224, 150, 4, s_f[CHROME]);
    p.disc(118, 106, 6, s_f[BLUE]);                      // foam
    p.disc(118, 106, 5, s_f[SHINE]);
    p.disc(131, 102, 5, s_f[BLUE]);
    p.disc(131, 102, 4, s_f[SHINE]);
    p.disc(108, 104, 4, s_f[BLUE]);
    p.disc(108, 104, 3, s_f[SHINE]);
  }
}

void kitchen(const Pen& p, bool night) {
  const Surf& s = s_surf[rooms::KITCHEN];
  shell(p, rooms::KITCHEN);
  for (int r = 0; r < 4; r++)                            // floor tiles: a checker
    for (int c = 0; c < 8; c++)
      if ((r + c) & 1) p.rect(c * 40, FLOOR_Y + 2 + r * 23, 40, 23, s.floorLo);
  window(p, WIN_LX, night);
  if (p.vis(TABLE)) {                                    // a table with a fruit bowl
    p.rect(38, 126, 5, 21, s_f[WOOD_LO]);
    p.rect(75, 126, 5, 21, s_f[WOOD_LO]);
    p.rect(36, 124, 46, 4, s_f[WOOD_LO]);
    p.rect(34, 120, 50, 6, s_f[WOOD]);
    p.disc(52, 107, 5, s_f[RED]);
    p.disc(63, 106, 5, s_f[ORANGE]);
    p.disc(57, 103, 4, s_f[GREEN]);
    p.oval(59, 114, 15, 6, s_f[BLUE]);
  }
  if (p.vis(FRIDGE)) {
    p.box(240, 60, 44, 87, s_f[FRAME]);
    p.rect(240, 96, 44, 3, s_f[CHROME]);
    p.rect(245, 68, 3, 22, s_f[CHROME]);
    p.rect(245, 103, 3, 30, s_f[CHROME]);
    p.rect(262, 74, 14, 12, s_f[SUN]);                   // a note and its magnet
    p.disc(269, 74, 2, s_f[RED]);
  }
}

void games(const Pen& p, bool night) {
  const Surf& s = s_surf[rooms::GAMES];
  shell(p, rooms::GAMES);
  static const int16_t DOT[6][2] = {{16, 46}, {58, 64}, {112, 44}, {208, 50}, {296, 52}, {300, 76}};
  for (const auto& d : DOT) p.disc(d[0], d[1], 3, s.wallLo);                           // polka dots on the wall
  for (int k = 0; k < 3; k++) {                                                        // play-mat tiles, offset rows
    p.rect(0, FLOOR_Y + 24 + 24 * k, W, 2, s.floorLo);
    for (int j = 0; j < 5; j++) p.rect((k & 1) * 32 + 64 * j, FLOOR_Y + 2 + 24 * k, 2, 22, s.floorLo);
  }
  window(p, WIN_RX, night);
  if (p.vis(RUG_PLAY)) {
    p.oval(160, 186, 74, 9, s_f[PINK_DEEP]);
    p.oval(160, 186, 58, 6, s_f[SUN]);
    p.oval(160, 186, 40, 3, s_f[MINT]);
  }
  if (p.vis(TOYBOX)) {
    p.box(34, 118, 48, 29, s_f[BLUE]);
    p.rect(34, 134, 48, 4, s_f[SUN]);
    p.box(32, 110, 52, 9, s_f[PINK_DEEP]);
    p.rect(44, 119, 4, 6, s_f[SUN]);
    p.rect(68, 119, 4, 6, s_f[SUN]);
  }
  if (p.vis(BALL)) {
    p.disc(256, 137, 9, s_f[RED]);
    p.rect(247, 136, 19, 2, s_f[FRAME]);
    p.disc(252, 133, 2, s_f[FRAME]);
  }
  if (p.vis(BLOCKS)) {
    p.box(268, 130, 18, 17, s_f[MINT]);
    p.box(272, 115, 12, 15, s_f[SUN]);
    p.disc(278, 122, 3, s_f[RED]);
  }
}

void backdropDraw(lv_event_t* e) {
  const int room = (int)(intptr_t)lv_event_get_user_data(e);
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  const bool night = theme::isNight();
  if (s_palNight != (night ? 1 : 0)) paletteFor(night);
  const Pen p{dc, a.x1, a.y1};
  switch (room) {
    case rooms::BEDROOM:  bedroom(p, night); break;
    case rooms::BATHROOM: bathroom(p, night); break;
    case rooms::KITCHEN:  kitchen(p, night); break;
    case rooms::GAMES:    games(p, night); break;
    default: break;
  }
}

// The wall and floor paint every pixel of the tile, so the backdrop tells LVGL it covers any area (the same
// direct write ui.cpp's sky makes: the base class has already answered NOT_COVER for a style-less object).
void backdropCover(lv_event_t* e) {
#ifdef BACKDROP_COVERS
  lv_cover_check_info_t* info = static_cast<lv_cover_check_info_t*>(lv_event_get_param(e));
  lv_area_t c;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_current_target(e)), &c);
  if (info->res != LV_COVER_RES_MASKED && info->area->x1 >= c.x1 && info->area->x2 <= c.x2 &&
      info->area->y1 >= c.y1 && info->area->y2 <= c.y2)
    info->res = LV_COVER_RES_COVER;
#else
  (void)e;
#endif
}

}  // namespace

lv_obj_t* build(lv_obj_t* tile, int room) {
  lv_obj_t* o = draw::obj(tile, 0, 0, W, H);   // not clickable: a press falls through to the tile
  lv_obj_add_event_cb(o, backdropDraw, LV_EVENT_DRAW_MAIN, (void*)(intptr_t)room);
  lv_obj_add_event_cb(o, backdropCover, LV_EVENT_COVER_CHECK, nullptr);
  return o;
}

}  // namespace interiors
