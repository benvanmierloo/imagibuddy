#pragma once
#include <lvgl.h>

// The naming keypad (openspec hatch-and-grow D12): a full-screen modal on lv_layer_top() with a
// title, the name so far, an AZERTY letter pad, an accent pad (e-acute e-grave ... u-diaeresis),
// delete and OK. Built on open and deleted on close (like the picker), so it costs heap only while
// it is up. Everything acts on lift (ui/taps, safer-choices D2). OK asks the name back first, "Heet ik Mochi?"
// (D6), in the same modal. Letters only, at most 8, "first upper, rest lower": the rules live in core/life.
// A buttonmatrix + three buttons rather than lv_keyboard / lv_textarea: those two stay disabled in
// lv_conf.h (flash), and the pad needs none of their editing features. Hardware-free (LVGL only), so
// the desktop simulator builds this file too. No lv_anim, no per-frame work.
namespace namepad {

// Yes to the question, with a non-empty name: `name` is normalised UTF-8 (valid until the callback returns).
// The pad does NOT close itself; the callback decides (main saves, then calls close()).
using DoneCb = void (*)(const char* name);
using CancelCb = void (*)();                   // the back arrow: nothing changed; the callback calls close()
using SwitchCb = void (*)();                   // the question appeared, or went back to the keyboard

// Ignored while already open. `cancel` shows a back arrow at the top left (renaming); a new pet has none.
void open(const char* prefill, DoneCb done, CancelCb cancel = nullptr);
void onSwitch(SwitchCb cb);                    // set once: main holds the touch back until it lifts
void close();                                  // deleted asynchronously (safe from its own events)
bool isOpen();
void showAccents(bool on);                     // the accent pad instead of the letters (sim shots)
const char* text();                            // the name typed so far
bool asking();                                 // the question is up
void accept();                                 // as OK, or as yes when the question is up (debug key, sim shots)

}  // namespace namepad
