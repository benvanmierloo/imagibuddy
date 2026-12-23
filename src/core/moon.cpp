#include "moon.h"
#include <math.h>

namespace moon {

namespace {
constexpr double MONTH_S = 29.530588853 * 86400.0;
constexpr int64_t NEW_MOON = 947182440;   // 2000-01-06 18:14 UTC
}

float phase(int64_t utc) {
  const double m = fmod((double)(utc - NEW_MOON), MONTH_S);
  const float p = (float)((m < 0 ? m + MONTH_S : m) / MONTH_S);
  return p < 1.0f ? p : 0.0f;
}

Span lit(float phase, float half) {
  const float k = cosf(6.2831853f * phase) * half;   // where the shadow's edge crosses this row
  return phase < 0.5f ? Span{k, half} : Span{-half, -k};
}

}  // namespace moon
