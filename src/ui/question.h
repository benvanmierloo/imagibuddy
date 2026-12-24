#pragma once
#include <lvgl.h>

// A question's two answers (safer-choices D4), the one place that decides their order: the answer that changes
// nothing on the left in pink, the one that goes ahead on the right in green. Both act on lift (ui/taps). For
// GUARD_MS after the question appeared, a touch on yes does nothing: a fast second tap must not answer it.
namespace question {

constexpr uint32_t GUARD_MS = 600;

// The row (120 + 16 + 120 px wide, 34 high); the caller places it. The guard starts now.
lv_obj_t* row(lv_obj_t* parent, const char* noText, const char* yesText, lv_event_cb_t onNo, lv_event_cb_t onYes);
void arm();                                         // start the guard again: a row built earlier is shown now
void guardedYes(lv_obj_t* yes, lv_event_cb_t cb);   // the guarded tap alone, for a yes button with its own look

}  // namespace question
