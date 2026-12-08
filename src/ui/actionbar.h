#pragma once
#include <lvgl.h>
#include "ui/rect.h"

// List-driven round action bar with pages (openspec candy-redesign D5, grove-and-rooms D3). One list
// of actions, each tagged with the page(s) it sits on; one page is shown at a time (the rooms: one
// page per room, plus the Grove's away page). A page's buttons are spread evenly across the width in
// list order, each a 36 px candy circle with a picture icon, inside a transparent hit container that
// tiles that page's share of the row (y 196..240) so off-circle taps and the flaky bottom panel edge
// still land. A page may reserve a strip at its left for a custom widget (the Grove's stars); its
// buttons then share the rest. Hardware-free (LVGL only): the desktop simulator builds this file too.
//
// Heap rules: every button is built once in build(); setPage() only shows / hides (and moves a button
// that sits on several pages). Ids are global, so the setters work whichever page is shown.
//
// Adding an action = one ActionDef in main.cpp's ACTIONS[] + an icon in img/ui/
// (then `bun run icons`).

struct ActionDef {
  uint8_t id;                    // passed back to onPress as the event user_data; unique in the list
  const lv_image_dsc_t* icon;    // 20 px picture (ui/icons.h); null = custom content in circle(id)
  uint32_t bgHex;                // candy background; the rim is derived from it
  bool rests = false;            // true: the button can rest (need-pacing D5): it gets a rest ring at boot
  uint8_t pages = 1;             // the pages it sits on, a bit per page (actionbar::onPage(p)); default page 0
  bool marker = false;           // true: the button carries the one marker dot (setMarker); built hidden at boot
};

namespace actionbar {

constexpr int MAX_PER_PAGE = 6;    // ui-theme: a page of more logs an error and shows the first six
constexpr int MAX_SLOTS = 16;      // buttons in the whole list
constexpr int MAX_PAGES = 8;
constexpr int TOP = 196;       // hit containers start here (every pose box ends at y 194)
constexpr int CIRCLE = 36;
constexpr int CIRCLE_CY = 218; // circle centre, 4 px above the bottom edge
constexpr int RING = 42;       // the rest ring around a resting button (3 px wide, just outside the circle)
constexpr int MARKER = 10;     // the marker dot's diameter (setMarker)
constexpr uint8_t REST_STEPS = 24;   // rest ring steps: 15 degrees each; REST_STEPS = ready (normal look)

constexpr uint8_t onPage(int p) { return (uint8_t)(1u << p); }

// Before build(): page p keeps its leftmost px (y 196..240) free for a widget; its buttons share the rest.
void reserveLeft(int page, int px);
Rect reservedRect(int page);       // {0,0,0,0} when the page reserves nothing
// The widget that fills page p's reserved strip (the Grove's stars): shown exactly while page p is shown
// and the bar is visible (setPage / setVisible), hidden otherwise. One widget per page; null removes it.
void setWidget(int page, lv_obj_t* widget);

// Build the bar on `screen` (after the scene, so it draws over it), every button hidden until setPage().
// A page with more than six actions logs "[actionbar] page P: too many actions" and keeps the first six.
// Logs each page's buttons and touch boxes. onPress fires on LV_EVENT_PRESSED (the press edge) with
// user_data = the ActionDef id.
void build(lv_obj_t* screen, const ActionDef* defs, int n, lv_event_cb_t onPress);

// Show page p's buttons, hide the rest. LVGL is touched only when the page changes. Logs the switch.
void setPage(int page);
int page();                                             // -1 before the first setPage

void setIcon(uint8_t id, const lv_image_dsc_t* icon);   // position and hit area stay
lv_obj_t* circle(uint8_t id);   // the button's circle, for custom content (an ActionDef with a null icon)
void setLatched(uint8_t id, bool latched);              // white ring while a mode (bath, bedtime) is on
void setVisible(bool visible);                          // the egg screen / a game replace the controls
// Care button rests (need-pacing D5). `step` 0..REST_STEPS: below REST_STEPS the button looks
// resting (greyed out: grey circle and rim, icon recoloured grey; the ring, in the button's colour,
// filled clockwise from 12 o'clock to step x 15 degrees); at REST_STEPS it looks normal. LVGL is touched only when the
// step changes, so a rest invalidates the ring REST_STEPS times. Only a button built with
// ActionDef.rests has a ring; any other id logs once and is ignored.
void setRest(uint8_t id, uint8_t step);
// The marker (every-animal-alive D9): a plain 10 px dot (theme::PINK_DEEP) on the rim of the one button built
// with ActionDef.marker (the Grove's animals button; it shows on both of that button's pages). A child of the
// button's hit container, not of the circle, so it does not sink with a press. Built hidden at boot; LVGL is
// touched only when the state changes. Ignored (logged once) if no button carries a marker.
void setMarker(bool on);
bool marker();                                          // the state shown now
// "Not now" (grove-and-rooms D3): a button whose action doesn't apply in the current state is shown
// pale (circle, rim and icon mixed ~60 % toward theme::NOT_NOW_PALE, by recolouring), with no ring. It
// stays pressable: the caller wiggles it (nudge) and says why. LVGL is touched only on a change.
void setAvailable(uint8_t id, bool available);
bool available(uint8_t id);
// A press on a resting or not-now button: a 300 ms left-right wiggle of the circle (translate_x -2, +2, -2, 0
// in whole pixels), timed by tick(now) from the loop clock (no lv_anim).
void nudge(uint8_t id);
void tick(uint32_t now);
Rect hitRect(uint8_t id);                              // {0,0,0,0} for an unknown id or a button not shown now
int count();                                            // buttons actually built
int idsOnPage(int page, uint8_t* out, int max);         // page's button ids, left to right (debug taps, tests)

}  // namespace actionbar
