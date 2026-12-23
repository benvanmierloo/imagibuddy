#pragma once
#include <stdint.h>

// The moon's shape from the date (real-weather D10). Hardware-free: native-tested, no network.
// From the mean lunar month, so at most about half a day off: not visible on a disc of 33 pixels.
namespace moon {

// 0 = new, 0.25 = growing half, 0.5 = full, 0.75 = shrinking half; always 0 <= phase < 1.
float phase(int64_t utc);

// The lit part of a disc's row that reaches `half` to each side of the centre, as offsets from the centre:
// [from, to]. Seen from the northern hemisphere: lit on the right while it grows, on the left while it shrinks.
struct Span { float from, to; };
Span lit(float phase, float half);

}  // namespace moon
