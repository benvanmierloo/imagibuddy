#include "ui.h"
#include "ui/theme.h"
#include "ui/decor.h"
#include "ui/fx.h"
#include "ui/rooms.h"
#include "ui/grove.h"
#include "ui/visitor.h"
#include <math.h>
#include "core/moon.h"
#include <stdio.h>
#if __has_include("src/core/lv_obj_event_private.h")
#include "src/core/lv_obj_event_private.h"   // lv_cover_check_info_t: the sky claims its area
#define SKY_COVERS 1
#endif

// RGB565 colours (the TFT_eSPI names these used to have).
static const uint16_t C_WHITE = 0xFFFF, C_RED = 0xF800, C_GREEN = 0x07E0, C_CYAN = 0x07FF;
static const uint16_t C_YELLOW = 0xFFE0, C_MAGENTA = 0xF81F, C_DARKGREY = 0x7BEF;
static const uint16_t C_DARKGREEN = 0x03E0, C_NAVY = 0x000F;

static const int SCR_W = 320, SCR_H = 240;
static const int SUN_R = 16;     // sun/moon radius (universal, not biome-specific)
static const int MOON_X = 262, MOON_Y = 56;   // the Grove's moon: clear of every animal, unlock and arrow tab (real-weather D10)
static const uint16_t MOON_LIT = 0xE73C;
static const int MAX_FF = 12;    // firefly pool size (positions come from the biome)
static const int MAX_BLADES = 32;

uint16_t SKY_COLOR    = 0x6DBC;
uint16_t GROUND_COLOR = 0xCD4B;
static SkyPhase s_phaseId = PHASE_DAY;
static uint32_t s_phase = 0;     // breeze phase (ms)

// The active biome supplies all scene props (palette, grass, trees, stars,
// fireflies) — AD-15. Read on every draw, so a swap needs no object churn.
static const Biome* biome() { return activeSpecies().biome; }

// ---------------------------------------------------------------- objects
static lv_obj_t* s_root;           // the world: tileview + overlay (hidden as one)
static lv_obj_t* s_tv;             // the rooms' tileview
static lv_obj_t* s_tile[rooms::COUNT];
static lv_obj_t* s_grove;          // = s_tile[rooms::GROVE]: parent of every layer below
static lv_obj_t* s_overlay;        // the non-sliding layer (pet, foreground, tabs ...)
static lv_obj_t* s_sky;            // sky/ground + stars
static lv_obj_t* s_cel;            // sun / moon
static lv_obj_t* s_trees;          // biome tree hook
static lv_obj_t* s_cloud[2];
static lv_obj_t* s_bird[3];
static lv_obj_t* s_ff[MAX_FF];
static lv_obj_t* s_flutter;        // wandering daytime butterfly
static lv_obj_t* s_poop[Pet::MAX_POOP];                    // the Grove's, in its layer between the critters and the grass
static lv_obj_t* s_roomPoop[rooms::COUNT][Pet::MAX_POOP];  // every indoor tile's own (the Grove's row stays null)
static lv_obj_t* s_grass;          // grass blades (sway)

// Mover state the draw callbacks read.
static int  s_celX = 288, s_celY = 52;  static bool s_celSun = true;
static bool s_celDrawnSun = true;
static float s_moon = 0.5f;            // core/moon's phase
static bool s_birdUp[3] = {false, false, false};
static bool s_flutterFlap = false;
static int8_t s_bladeDx[MAX_BLADES];

static const int CLOUD_Y[2] = {50, 72};
static const int BIRD_Y[3]  = {58, 86, 66};

// Object boxes: (x, y) is the art's anchor, the box is what the object covers.
static void celBox(int cx, int cy, int& x, int& y) { x = cx - SUN_R; y = cy - SUN_R; }
static const int CEL_D = 2 * SUN_R + 1;
static const int CLOUD_W = 44, CLOUD_H = 16;     // anchor at (+4, +3)
static const int BIRD_W = 10, BIRD_H = 8;        // anchor at (+1, +3)
static const int FF_W = 5;                       // anchor at centre (+2, +2)
static const int FLUT_W = 31, FLUT_H = 20;       // anchor at (+15, +9)

static lv_area_t coords(lv_event_t* e) {
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  return a;
}

// ---------------------------------------------------------------- art
void drawAcaciaTree(DrawCtx& dc, int bx, int by) {
  if (!draw::visible(dc, bx - 25, by - 62, 50, 62)) return;
  draw::fillRect(dc, bx - 2, by - 42, 4, 42, 0x6A40);             // trunk
  draw::line(dc, bx, by - 40, bx - 9, by - 48, 0x6A40);           // branches
  draw::line(dc, bx, by - 40, bx + 9, by - 48, 0x6A40);
  draw::fillRect(dc, bx - 22, by - 54, 44, 9, 0x33A0);            // flat-top canopy
  draw::fillRect(dc, bx - 17, by - 58, 34, 6, 0x3BC0);
  draw::fillRect(dc, bx - 10, by - 61, 20, 4, 0x4440);
}

// n % of b in a, RGB565.
static uint16_t mix(uint16_t a, uint16_t b, int n) {
  const int r = ((a >> 11) * (100 - n) + (b >> 11) * n + 50) / 100;
  const int g = ((a >> 5 & 63) * (100 - n) + (b >> 5 & 63) * n + 50) / 100;
  const int l = ((a & 31) * (100 - n) + (b & 31) * n + 50) / 100;
  return (uint16_t)(r << 11 | g << 5 | l);
}

static void drawCelestialAt(DrawCtx& dc, int cx, int cy, bool sun) {
  if (sun) {
    draw::fillCircle(dc, cx, cy, SUN_R, 0xFEC0);              // warm yellow
    draw::fillCircle(dc, cx - 4, cy - 4, SUN_R / 2, 0xFF30);  // highlight
  } else {
    drawMoon(dc, cx, cy, SUN_R);
  }
}

// The whole disc, faint, then the lit part row by row (its edge is an ellipse).
void drawMoon(DrawCtx& dc, int cx, int cy, int r) {
  if (!draw::visible(dc, cx - r, cy - r, 2 * r + 1, 2 * r + 1)) return;
  draw::fillCircle(dc, cx, cy, r, mix(SKY_COLOR, MOON_LIT, 14));
  const moon::Span mid = moon::lit(s_moon, r + 0.5f);
  if (mid.to - mid.from < 1.0f) return;           // around new moon: a sliver under a pixel would be a dotted rim
  for (int y = -r; y <= r; y++) {
    if (!draw::visible(dc, cx - r, cy + y, 2 * r + 1, 1)) continue;
    const moon::Span s = moon::lit(s_moon, sqrtf((r + 0.5f) * (r + 0.5f) - (float)(y * y)));
    const int x0 = (int)ceilf(s.from), x1 = (int)floorf(s.to);
    if (x1 >= x0) draw::fillRect(dc, cx + x0, cy + y, x1 - x0 + 1, 1, MOON_LIT);
  }
}

static void drawCloud(DrawCtx& dc, int x, int y, uint16_t c) {
  const int dx[4] = {7, 18, 28, 17}, dy[4] = {4, 3, 4, 7};
  const int rx[4] = {8, 10, 7, 20},  ry[4] = {4, 5, 4, 2};
  for (int k = 0; k < 4; k++) draw::fillEllipse(dc, x + dx[k], y + dy[k], rx[k], ry[k], c);
}

static void drawBird(DrawCtx& dc, int x, int y, bool up) {
  const uint16_t c = 0x4208;
  if (up) { draw::line(dc, x, y + 2, x + 3, y - 1, c); draw::line(dc, x + 3, y - 1, x + 6, y + 2, c); }
  else    { draw::line(dc, x, y,     x + 3, y + 2, c); draw::line(dc, x + 3, y + 2, x + 6, y,     c); }
}

static void drawPoop(DrawCtx& dc, int x, int y) {
  draw::fillEllipse(dc, x,     y,     11, 5, 0x6B40);   // base coil (brown)
  draw::fillEllipse(dc, x - 1, y - 6,  8, 4, 0x7BC0);
  draw::fillEllipse(dc, x,     y - 11, 5, 3, 0x9CC0);
}

void drawApple(DrawCtx& dc, int x, int y, int r) {
  if (r <= 0) return;
  draw::fillCircle(dc, x, y, r, C_RED);
  draw::fillCircle(dc, x - r / 3, y - r / 3, r / 4 + 1, 0xFBCC);                 // shine
  draw::fillRect(dc, x, y - r - 3, 1, 4, 0x6300);                                // stem
  draw::fillTriangle(dc, x + 1, y - r - 2, x + 7, y - r - 5, x + 4, y - r + 1, C_GREEN);  // leaf
}

void drawSparkle(DrawCtx& dc, int x, int y, int s, uint16_t color) {
  if (s <= 0) return;
  draw::fillRect(dc, x, y - s, 1, 2 * s + 1, color);
  draw::fillRect(dc, x - s, y, 2 * s + 1, 1, color);
  const int d = s / 2;                                  // shorter diagonals
  if (d > 0) { draw::line(dc, x - d, y - d, x + d, y + d, color); draw::line(dc, x - d, y + d, x + d, y - d, color); }
}

void drawButterfly(DrawCtx& dc, int x, int y, bool flapOpen) {
  const uint16_t wing = 0xFC60, edge = 0x6180;
  const int wf = flapOpen ? 7 : 3, wh = flapOpen ? 4 : 6;
  draw::fillEllipse(dc, x - wf, y - 1, wf, wh, wing);              // upper wings
  draw::fillEllipse(dc, x + wf, y - 1, wf, wh, wing);
  draw::fillEllipse(dc, x - wf + 1, y + 3, wf - 1, wh - 1, wing);  // lower wings
  draw::fillEllipse(dc, x + wf - 1, y + 3, wf - 1, wh - 1, wing);
  draw::fillRect(dc, x, y - 5, 1, 11, edge);                       // body
  draw::pixel(dc, x - 1, y - 6, edge);                             // antennae
  draw::pixel(dc, x + 1, y - 6, edge);
}

void drawBubble(DrawCtx& dc, int x, int y, int r) {
  draw::circle(dc, x, y, r, 0xCE79);                    // pale blue-white ring
  draw::pixel(dc, x - r / 2, y - r / 2, C_WHITE);       // highlight
}

void drawKite(DrawCtx& dc, int x, int y, int tailPhase) {
  draw::fillTriangle(dc, x, y - 5, x - 5, y, x + 5, y, 0xF800);    // red upper sail
  draw::fillTriangle(dc, x - 5, y, x + 5, y, x, y + 7, 0xFFE0);    // yellow lower sail
  draw::line(dc, x, y - 5, x, y + 7, 0x4208);                      // spine
  draw::line(dc, x - 5, y, x + 5, y, 0x4208);                      // spar
  const int tx = x + ((tailPhase & 1) ? 2 : -2);                   // single tail bow
  draw::fillTriangle(dc, x - 2, y + 7, x + 2, y + 7, tx, y + 10, 0xFB40);
}

void drawZ(DrawCtx& dc, int x, int y, int s, uint16_t c) {
  const int w = 5 * s, h = 7 * s;
  draw::fillRect(dc, x, y, w, s, c);                   // top bar
  draw::fillRect(dc, x, y + h - s, w, s, c);           // bottom bar
  for (int k = 0; k < s; k++) draw::line(dc, x + w - 1 - k, y + s, x + s - 1 - k, y + h - s - 1, c);   // diagonal
}

// ---------------------------------------------------------------- the grey sky (real-weather D9)
static ui::Cover s_cover = ui::Cover::Few;
static bool s_rainbow = false;
static bool darkSky(SkyPhase p) { return p == PHASE_NIGHT || p == PHASE_DAWN || p == PHASE_DUSK; }

// The cloud bank under the top bar: it stands still, so it is part of the sky and moves nothing.
static void drawBank(DrawCtx& dc) {
  const uint16_t c[2] = {mix(SKY_COLOR, 0xFFFF, darkSky(s_phaseId) ? 12 : 45), mix(SKY_COLOR, 0x632D, 18)};
  static const int8_t E[4][4] = {{14, 9, 16, 8}, {34, 6, 19, 11}, {54, 9, 16, 8}, {34, 14, 34, 5}};
  for (int i = 0; i < 6; i++) {
    const int x = -18 + 62 * i, y = 30 + 7 * i % 11;
    if (draw::visible(dc, x - 2, y - 5, 73, 25)) for (const auto& e : E) draw::fillEllipse(dc, x + e[0], y + e[1], e[2], e[3], c[i & 1]);
  }
}

static void drawRainbow(DrawCtx& dc) {
  static const uint16_t C[6] = {0xF2CB, 0xFCE8, 0xFEE8, 0x5E8C, 0x4D9D, 0x9BBA};   // outside in
  for (int i = 0; i < 6; i++) draw::archBand(dc, 178, 172, 136 - 5 * i, 6, mix(C[i], SKY_COLOR, 22));
}

// ---------------------------------------------------------------- layer callbacks
static void skyDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  const int hz = horizonY();
  const bool grey = s_cover == ui::Cover::Overcast;
  draw::fillRect(dc, 0, 0, SCR_W, hz, SKY_COLOR);
  if (s_rainbow) drawRainbow(dc);
  draw::fillRect(dc, 0, hz, SCR_W, SCR_H - hz, GROUND_COLOR);
  if (grey) drawBank(dc);
  const Biome* bio = biome();
  if (s_phaseId == PHASE_NIGHT && bio && !grey)
    for (int i = 0; i < bio->starN; i++) draw::pixel(dc, bio->stars[i].x, bio->stars[i].y, 0xFFFF);
}

// The sky + ground rects paint every pixel of the screen, so the sky tells LVGL it
// covers any area: each refresh area then starts drawing at the sky instead of at the
// (transparent) screen and scene root, saving their draw calls once per area.
// (lv_event_set_cover_res only strengthens a result, and the base class has already
// said NOT_COVER because the sky has no background style, hence the direct write.)
static void skyCover(lv_event_t* e) {
#ifdef SKY_COVERS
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

static void treesDraw(lv_event_t* e) {
  const Biome* bio = biome();
  if (!bio || !bio->treeDraw) return;
  DrawCtx dc = draw::ctx(e);
  for (int i = 0; i < bio->treeN; i++) {
    const TreePos& t = bio->trees[i];
    if (draw::visible(dc, t.x - 25, t.baseY - 62, 50, 62)) bio->treeDraw(dc, t.x, t.baseY);
  }
}

// The wind day (fresh-days-and-wardrobe D7): every blade sways twice as far (ui::setWind).
static int s_windK = 1;
static void bladeBox(const Blade& b, lv_area_t& a) {
  const int amp = b.amp * s_windK;
  a.x1 = b.x - (amp + 3); a.x2 = b.x + amp + 2;
  a.y1 = b.y - b.h - 1;   a.y2 = b.y;
}
static int bladeDxLive(const Blade& b) { return (int)(b.amp * s_windK * sinf((s_phase + b.x * 9) / 360.0f)); }

static void grassDraw(lv_event_t* e) {
  const Biome* bio = biome();
  if (!bio) return;
  DrawCtx dc = draw::ctx(e);
  for (int i = 0; i < bio->grassN; i++) {
    const Blade& b = bio->grass[i];
    lv_area_t a; bladeBox(b, a);
    if (!draw::visible(dc, a.x1, a.y1, a.x2 - a.x1 + 1, a.y2 - a.y1 + 1)) continue;
    const int dx = i < MAX_BLADES ? s_bladeDx[i] : bladeDxLive(b);
    draw::line(dc, b.x, b.y, b.x - 2 + dx, b.y - b.h + 2, b.c);
    draw::line(dc, b.x, b.y, b.x + dx,     b.y - b.h,     b.c);
    draw::line(dc, b.x, b.y, b.x + 2 + dx, b.y - b.h + 2, b.c);
  }
}

static void celDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e);
  drawCelestialAt(dc, a.x1 + SUN_R, a.y1 + SUN_R, s_celDrawnSun);
}
static void cloudDraw(lv_event_t* e) { DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e); drawCloud(dc, a.x1 + 4, a.y1 + 3, s_cover == ui::Cover::Overcast ? mix(SKY_COLOR, 0xFFFF, 55) : 0xF79E); }
static void birdDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e);
  const int i = (int)(intptr_t)lv_event_get_user_data(e);
  drawBird(dc, a.x1 + 1, a.y1 + 3, s_birdUp[i]);
}
static void ffDraw(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e);
  draw::fillCircle(dc, a.x1 + 2, a.y1 + 2, 1, 0xC7E0);
  draw::pixel(dc, a.x1 + 2, a.y1 + 2, 0xFFE0);
}
static void flutterDraw(lv_event_t* e) { DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e); drawButterfly(dc, a.x1 + 15, a.y1 + 9, s_flutterFlap); }
static void poopDraw(lv_event_t* e) { DrawCtx dc = draw::ctx(e); const lv_area_t a = coords(e); drawPoop(dc, a.x1 + 13, a.y1 + 15); }

// ---------------------------------------------------------------- scene API
namespace ui {

// A bare container that never scrolls, shows no scrollbar and takes no press (a press on it
// falls through to what is below, or to the screen).
static void bare(lv_obj_t* o) {
  lv_obj_set_flag(o, LV_OBJ_FLAG_SCROLLABLE, false);
  lv_obj_set_flag(o, LV_OBJ_FLAG_CLICKABLE, false);
  lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
}

void buildScene(lv_obj_t* screen) {
  lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, 0);   // the sky layer paints every pixel
  s_root = draw::obj(screen, 0, 0, SCR_W, SCR_H);

  // The rooms (grove-and-rooms D1): a horizontal 5-tile tileview. The finger never drags it
  // (not scrollable); rooms::go scrolls it. remove_style_all drops the theme's opaque screen
  // style and the tiles' local pct position / size, so those are set again in pixels
  // (lv_tileview_set_tile_by_index finds a tile by its x).
  s_tv = lv_tileview_create(s_root);
  lv_obj_remove_style_all(s_tv);
  lv_obj_set_pos(s_tv, 0, 0);
  lv_obj_set_size(s_tv, SCR_W, SCR_H);
  bare(s_tv);
  for (int i = 0; i < rooms::COUNT; i++) {
    s_tile[i] = lv_tileview_add_tile(s_tv, (uint8_t)i, 0, LV_DIR_HOR);
    lv_obj_remove_style_all(s_tile[i]);
    lv_obj_set_pos(s_tile[i], i * SCR_W, 0);
    lv_obj_set_size(s_tile[i], SCR_W, SCR_H);
    bare(s_tile[i]);
  }
  s_grove = s_tile[rooms::GROVE];

  // The grove: the scene tree as it always was, at the same coordinates, on its tile.
  s_sky   = draw::obj(s_grove, 0, 0, SCR_W, SCR_H, skyDraw);
  lv_obj_add_event_cb(s_sky, skyCover, LV_EVENT_COVER_CHECK, nullptr);
  int cx, cy; celBox(s_celX, s_celY, cx, cy);
  s_cel   = draw::obj(s_grove, cx, cy, CEL_D, CEL_D, celDraw);
  s_trees = draw::obj(s_grove, 0, 0, SCR_W, SCR_H, treesDraw);
  grove_view::buildBack(s_grove);   // the treehouse, pond and swing (D9): in front of the trees, behind everything below
  decor::build(s_grove);   // seasons / birthday layer + props: behind the clouds, poop, grass and the pet
  for (int i = 0; i < 2; i++) { s_cloud[i] = draw::obj(s_grove, -100, CLOUD_Y[i] - 3, CLOUD_W, CLOUD_H, cloudDraw); draw::show(s_cloud[i], false); }
  for (int i = 0; i < 3; i++) {
    s_bird[i] = draw::obj(s_grove, -100, BIRD_Y[i] - 3, BIRD_W, BIRD_H);
    lv_obj_add_event_cb(s_bird[i], birdDraw, LV_EVENT_DRAW_MAIN, (void*)(intptr_t)i);
    draw::show(s_bird[i], false);
  }
  for (int i = 0; i < MAX_FF; i++) { s_ff[i] = draw::obj(s_grove, 0, 0, FF_W, FF_W, ffDraw); draw::show(s_ff[i], false); }
  s_flutter = draw::obj(s_grove, -100, 0, FLUT_W, FLUT_H, flutterDraw); draw::show(s_flutter, false);
  grove_view::buildPuddle(s_grove); // the wet day's puddle / snow pile (D7): on the ground, behind the visitor
  visitor_view::build(s_grove);     // the day's visitor (fresh-days-and-wardrobe D7): a critter, behind the poop and grass
  for (int i = 0; i < Pet::MAX_POOP; i++) {
    s_poop[i] = draw::obj(s_grove, POOP_X[i] - 13, POOP_Y[i] - 15, POOP_W, POOP_H, poopDraw);
    draw::show(s_poop[i], false);
  }
  s_grass = draw::obj(s_grove, 0, 0, SCR_W, SCR_H, grassDraw);
  grove_view::buildFront(s_grove);  // the flowers (D9): in front of the grass, behind the pet (overlay)
  grove_view::buildBall(s_grove);   // the kick ball resting in the grass (D11): in front of the flowers

  // The indoor tiles' poop (D5): the same spots, in each tile's own layer. rooms::build adds the
  // backdrops later and sends them to the back of the tile, so these draw above them.
  for (int r = 0; r < rooms::COUNT; r++) {
    if (r == rooms::GROVE) continue;
    for (int i = 0; i < Pet::MAX_POOP; i++) {
      s_roomPoop[r][i] = draw::obj(s_tile[r], POOP_X[i] - 13, POOP_Y[i] - 15, POOP_W, POOP_H, poopDraw);
      draw::show(s_roomPoop[r][i], false);
    }
  }

  // The overlay: above every tile, a plain container (no style at all: no background, no
  // opacity, no transform, §6 rule 12), not clickable, so presses fall through to the tile.
  s_overlay = draw::obj(s_root, 0, 0, SCR_W, SCR_H);
  bare(s_overlay);

  lv_tileview_set_tile_by_index(s_tv, rooms::GROVE, 0, LV_ANIM_OFF);   // boot shows the Grove
  onSpeciesChanged();
}

lv_obj_t* sceneRoot() { return s_root; }
lv_obj_t* tileview() { return s_tv; }
lv_obj_t* roomTile(int room) { return room >= 0 && room < rooms::COUNT ? s_tile[room] : nullptr; }
lv_obj_t* groveTile() { return s_grove; }
lv_obj_t* overlay() { return s_overlay; }

void repaint() { if (s_root) lv_obj_invalidate(s_root); }

// Shrink a full-width layer to the rows it can draw in: LVGL runs an object's draw
// callback for every invalidated area it overlaps, so a full-screen grass / tree layer
// cost a callback per falling flake, bird and pet part (frame-time-regression).
static void fitBand(lv_obj_t* o, int y0, int y1) {
  if (y1 < y0) { y0 = 0; y1 = 0; }
  if (lv_obj_get_y(o) != y0 || lv_obj_get_height(o) != y1 - y0 + 1) {
    lv_obj_set_pos(o, 0, y0);
    lv_obj_set_size(o, SCR_W, y1 - y0 + 1);
  }
}

void onSpeciesChanged() {
  decor::setHorizon(horizonY());
  const Biome* bio = biome();
  int gy0 = SCR_H, gy1 = -1, ty0 = SCR_H, ty1 = -1;
  if (bio) {
    for (int i = 0; i < bio->grassN; i++) {           // bladeBox's rows
      const Blade& b = bio->grass[i];
      if (b.y - b.h - 1 < gy0) gy0 = b.y - b.h - 1;
      if (b.y > gy1) gy1 = b.y;
    }
    if (bio->treeDraw) for (int i = 0; i < bio->treeN; i++) {   // treesDraw's cull box
      const TreePos& t = bio->trees[i];
      if (t.baseY - 62 < ty0) ty0 = t.baseY - 62;
      if (t.baseY - 1 > ty1) ty1 = t.baseY - 1;
    }
  }
  fitBand(s_grass, gy0, gy1);
  fitBand(s_trees, ty0, ty1);
  grove_view::layout();   // the unlocks at this biome's layout and horizon
  for (int i = 0; i < MAX_BLADES; i++) s_bladeDx[i] = (bio && i < bio->grassN) ? (int8_t)bladeDxLive(bio->grass[i]) : 0;
  for (int i = 0; i < MAX_FF; i++) draw::show(s_ff[i], false);   // previous biome's fireflies; re-lit next tick
  repaint();
}

void setPhase(uint32_t now) { s_phase = now; }

static void moveTo(lv_obj_t* o, int x, int y) {
  if (lv_obj_get_x(o) != x || lv_obj_get_y(o) != y) lv_obj_set_pos(o, x, y);
}

static bool s_sceneryOn = true;

static void areaJoin(lv_area_t& r, const lv_area_t& a, const lv_area_t& b) {
  r.x1 = a.x1 < b.x1 ? a.x1 : b.x1; r.y1 = a.y1 < b.y1 ? a.y1 : b.y1;
  r.x2 = a.x2 > b.x2 ? a.x2 : b.x2; r.y2 = a.y2 > b.y2 ? a.y2 : b.y2;
}

// Game mode (play-and-games D5): the moving scenery (clouds, birds, critters, grass, trees) is hidden; the
// sky / ground and the sun or moon stay as the backdrop. Off = skipped in animateScenery().
void setScenery(bool on) {
  if (on == s_sceneryOn) return;
  s_sceneryOn = on;
  if (s_trees) draw::show(s_trees, on);
  if (s_grass) draw::show(s_grass, on);
  grove_view::setScenery(on);   // the unlocks go with the trees and grass
  visitor_view::setScenery(on); // and the day's visitor with the critters
  if (!on) {
    for (int i = 0; i < 2; i++) draw::show(s_cloud[i], false);
    for (int i = 0; i < 3; i++) draw::show(s_bird[i], false);
    for (int i = 0; i < MAX_FF; i++) draw::show(s_ff[i], false);
    draw::show(s_flutter, false);
  }
}

// Scenery moves only when seen (D6): the flag follows the room (roomChanged). Positions come from the
// loop's absolute clock (s_phase), so a long pause leaves no accumulated step to catch up.
static bool s_groveShown = true;   // boot shows the Grove
static uint32_t s_passes = 0;      // animateScenery bodies run (debug evidence that indoors none do)

void animateScenery() {
  if (!s_groveShown) return;         // another room: nothing here is on screen
  s_passes++;
  const Biome* bio = biome();
  if (!s_sceneryOn) {                    // only the sun keeps moving
    int cx, cy; celBox(s_celX, s_celY, cx, cy);
    moveTo(s_cel, cx, cy);
    if (s_celSun != s_celDrawnSun) { s_celDrawnSun = s_celSun; lv_obj_invalidate(s_cel); }
    return;
  }

  // Grass: invalidate only the blades whose tip moved (absolute coords), merged into a
  // few clusters. Every invalidated area costs a whole scene pass, and LVGL only joins
  // areas that touch, so 16 swaying blades meant up to 16 passes a frame and (with the
  // seasonal particles) overflowed LVGL's 32-area buffer into full-screen redraws.
  // A blade joins a cluster when that adds fewer pixels than a pass costs.
  if (bio) {
    constexpr int MAX_CL = 4, MERGE_PX = 1200;
    lv_area_t cl[MAX_CL];
    int ncl = 0;
    for (int i = 0; i < bio->grassN && i < MAX_BLADES; i++) {
      const int dx = bladeDxLive(bio->grass[i]);
      if (dx == s_bladeDx[i]) continue;
      s_bladeDx[i] = (int8_t)dx;
      lv_area_t a; bladeBox(bio->grass[i], a);
      int best = -1, bestCost = 0;
      for (int k = 0; k < ncl; k++) {
        lv_area_t u;
        areaJoin(u, cl[k], a);
        const int cost = (int)lv_area_get_size(&u) - (int)lv_area_get_size(&cl[k]) - (int)lv_area_get_size(&a);
        if (best < 0 || cost < bestCost) { best = k; bestCost = cost; }
      }
      if (best >= 0 && (bestCost < MERGE_PX || ncl == MAX_CL)) { const lv_area_t c = cl[best]; areaJoin(cl[best], c, a); }
      else cl[ncl++] = a;
    }
    for (int k = 0; k < ncl; k++) lv_obj_invalidate_area(s_grass, &cl[k]);
  }

  // Clouds drift slowly; birds fly and flap.
  for (int i = 0; i < 2; i++) {
    moveTo(s_cloud[i], (int)((s_phase / 70 + i * 190) % 400) - 40 - 4, CLOUD_Y[i] - 3);
    draw::show(s_cloud[i], s_cover != Cover::Clear);
  }
  for (int i = 0; i < 3; i++) {
    const bool up = ((s_phase / 160 + i) & 1);
    moveTo(s_bird[i], (int)((s_phase / 28 + i * 140) % 380) - 20 - 1, BIRD_Y[i] - 3);
    if (up != s_birdUp[i]) { s_birdUp[i] = up; lv_obj_invalidate(s_bird[i]); }
    draw::show(s_bird[i], true);
  }

  // The sun's arc (and the sun<->moon swap).
  int cx, cy; celBox(s_celX, s_celY, cx, cy);
  moveTo(s_cel, cx, cy);
  if (s_celSun != s_celDrawnSun) { s_celDrawnSun = s_celSun; lv_obj_invalidate(s_cel); }

  // Critters: fireflies blink at dusk/night; a butterfly wanders low by day,
  // ducking behind the pet (it's below the pet in z-order).
  const bool night = (s_phaseId == PHASE_DUSK || s_phaseId == PHASE_NIGHT);
  const bool day   = (s_phaseId >= PHASE_DAWN && s_phaseId <= PHASE_AFTERNOON) && s_cover != Cover::Overcast;
  const int ffn = bio ? (bio->ffN < MAX_FF ? bio->ffN : MAX_FF) : 0;
  for (int i = 0; i < MAX_FF; i++) {
    const bool lit = i < ffn && night && (sinf((s_phase + i * 1700) / 420.0f) > 0.25f);
    if (lit) {
      const int nx = bio->fireflies[i].x + (int)(6.0f * sinf((s_phase + i * 900)  / 700.0f));
      const int ny = bio->fireflies[i].y + (int)(4.0f * sinf((s_phase + i * 1300) / 500.0f));
      moveTo(s_ff[i], nx - 2, ny - 2);
    }
    draw::show(s_ff[i], lit);
  }
  if (day) {
    const int  nx   = (int)((s_phase / 45) % 360) - 20;
    const int  ny   = 130 + (int)(8.0f * sinf(s_phase / 260.0f));
    const bool flap = (s_phase / 120) & 1;
    moveTo(s_flutter, nx - 15, ny - 9);
    if (flap != s_flutterFlap) { s_flutterFlap = flap; lv_obj_invalidate(s_flutter); }
  }
  draw::show(s_flutter, day);

  visitor_view::tick(s_phase);   // the day's visitor (D7): main's gate keeps it away at night
}

void setWind(bool on) {
  const int k = on ? 2 : 1;
  if (k == s_windK) return;
  s_windK = k;
  const Biome* bio = biome();   // the sway re-latched for the new amplitude, the whole grass band drawn again
  for (int i = 0; i < MAX_BLADES; i++) s_bladeDx[i] = (bio && i < bio->grassN) ? (int8_t)bladeDxLive(bio->grass[i]) : 0;
  if (s_grass) lv_obj_invalidate(s_grass);
  printf("[grove] grass sway %s\n", on ? "x2 (wind)" : "normal");
}

// The day's weather (fresh-days-and-wardrobe D7): the drift in place of the season's, the grass, the puddle or pile.
static today::Weather s_weather = today::Weather::None;
void setWeather(today::Weather w) {
  using today::Weather; using grove_view::Wet;
  setWeather(w, w == Weather::Wind, w == Weather::Rain ? Wet::Puddle : w == Weather::Snow ? Wet::Pile : Wet::None);
}
void setWeather(today::Weather w, bool windy, grove_view::Wet lying) {
  setWind(windy);
  grove_view::setWet(lying);
  if (w == s_weather) return;
  s_weather = w;
  using today::Weather;
  switch (w) {
    case Weather::Rain: fx::setWeather(true, fx::Particle::Drop); break;
    case Weather::Snow: fx::setWeather(true, fx::Particle::Flake); break;
    case Weather::Wind: fx::setWeather(true, fx::Particle::Leaf, fx::Motion::Blow); break;
    default:            fx::setWeather(false); break;
  }
  printf("[today] weather %s\n", today::weatherName(w));
}
today::Weather weather() { return s_weather; }

void setSky(Cover c, bool rainbow) {
  if (c == s_cover && rainbow == s_rainbow) return;
  s_cover = c;
  s_rainbow = rainbow;
  printf("[grove] sky %s%s\n", c == Cover::Clear ? "clear" : c == Cover::Few ? "with clouds" : "overcast", rainbow ? ", rainbow" : "");
  draw::show(s_cel, c != Cover::Overcast);
  setSkyPhase(s_phaseId);           // the colours, and the whole scene once
}
bool overcast() { return s_cover == Cover::Overcast; }

void setPoops(uint8_t count) {
  for (int i = 0; i < Pet::MAX_POOP; i++) {
    draw::show(s_poop[i], i < count);
    for (int r = 0; r < rooms::COUNT; r++)
      if (s_roomPoop[r][i]) draw::show(s_roomPoop[r][i], i < count);
  }
}

void roomChanged(int from, int to) {
  (void)from;
  const bool grove = to == rooms::GROVE;
  if (grove == s_groveShown) return;
  s_groveShown = grove;
  fx::pauseAmbient(!grove);          // the drift lives on the overlay: it would fall through every room
  visitor_view::groveShown(grove);   // so does the visitor's front twin (a moment cut short by the room change)
  if (grove) {
    // Back home: the grass stood still and the movers sat where they were left. Re-latch the sway and
    // place everything for now, before the switch frame draws (this runs inside go()).
    const Biome* bio = biome();
    for (int i = 0; i < MAX_BLADES; i++) s_bladeDx[i] = (bio && i < bio->grassN) ? (int8_t)bladeDxLive(bio->grass[i]) : 0;
    animateScenery();
  }
  printf("[rooms] scenery %s (room %d, particles %d)\n", grove ? "running" : "paused", to, fx::activeParticles());
}

#ifdef DEBUG_KEYS
void sceneryStatus() {
  printf("[rooms] scenery %s, passes %lu, particles %d, cloud x %d\n", s_groveShown ? "running" : "paused",
         (unsigned long)s_passes, fx::activeParticles(), s_cloud[0] ? (int)lv_obj_get_x(s_cloud[0]) : -1);
  for (int r = 0; r < rooms::COUNT; r++) {   // each indoor tile: the backdrop at the back, the poop above it
    if (r == rooms::GROVE) continue;
    int shown = 0;
    for (int i = 0; i < Pet::MAX_POOP; i++) shown += lv_obj_has_flag(s_roomPoop[r][i], LV_OBJ_FLAG_HIDDEN) ? 0 : 1;
    lv_obj_t* back = lv_obj_get_child(s_tile[r], 0);
    printf("[rooms] tile %d: %u children, child 0 is %dx%d, poop at index %d..%d, %d shown\n", r,
           (unsigned)lv_obj_get_child_count(s_tile[r]), (int)lv_obj_get_width(back), (int)lv_obj_get_height(back),
           (int)lv_obj_get_index(s_roomPoop[r][0]), (int)lv_obj_get_index(s_roomPoop[r][Pet::MAX_POOP - 1]), shown);
  }
}
#endif

}  // namespace ui

void setSun(int cx, int cy) { s_celX = cx; s_celY = cy; s_celSun = true; }
void setMoon(float phase) {
  s_celX = MOON_X; s_celY = MOON_Y; s_celSun = false;
  if (fabsf(phase - s_moon) < 0.004f) return;      // under three hours: no pixel worth a redraw
  s_moon = phase;
  if (s_cel && !s_celDrawnSun) lv_obj_invalidate(s_cel);
}

void setSkyPhase(SkyPhase p) {
  s_phaseId = p;
  const Biome* b = biome();   // palette table travels with the species (AD-15)
  if (b) { SKY_COLOR = b->palette[p].sky; GROUND_COLOR = b->palette[p].ground; }
  if (b && s_cover == ui::Cover::Overcast) {   // one grey for every world, so each keeps its character
    const bool dark = darkSky(p);
    SKY_COLOR = dark ? mix(SKY_COLOR, 0x2966, 40) : mix(SKY_COLOR, 0x94D4, 62);
    GROUND_COLOR = dark ? mix(GROUND_COLOR, 0x1082, 20) : mix(GROUND_COLOR, 0x4A8A, 26);
  }
  theme::setNight(p == PHASE_DUSK || p == PHASE_NIGHT);   // chrome flips in the same frame as the sky
  // The indoor backdrops (ui/interiors) read SKY_COLOR and the night flag at draw time, and they are
  // children of the scene root, so this invalidation repaints the shown room's window and colours; a
  // room that is off screen repaints in full when it is switched to.
  ui::repaint();
}

SkyPhase currentSkyPhase() { return s_phaseId; }

// ---------------------------------------------------------------- controls
namespace ui {

// Status line (kind-care-rules): a cream pill, centred in the scene band y 28..192
// (clear of the top bar and the action bar). The context button lives in the action bar.
static lv_obj_t* s_status = nullptr;
static TextId    s_statusId = TextId::Count;

void buildControls(lv_obj_t* screen) {
  s_status = lv_label_create(screen);
  lv_obj_remove_style_all(s_status);
  lv_obj_add_style(s_status, &theme::statePill, 0);
  lv_obj_set_style_max_width(s_status, 300, 0);
  lv_label_set_long_mode(s_status, LV_LABEL_LONG_WRAP);
  lv_obj_align(s_status, LV_ALIGN_TOP_MID, 0, 84);
  draw::show(s_status, false);
}

void setStatus(TextId id) {
  s_statusId = id;
  if (!s_status) return;
  if (id == TextId::Count) { draw::show(s_status, false); return; }
  lv_label_set_text(s_status, tr(id));
  draw::show(s_status, true);
}

void relabel() {
  setStatus(s_statusId);
}

}  // namespace ui
