#include "version.h"
#include <string.h>

namespace version {

bool parse(const char* s, size_t len, Version& out) {
  uint16_t part[3] = {0, 0, 0};
  size_t i = 0;
  for (int p = 0; p < 3; p++) {
    if (p) {
      if (i >= len || s[i] != '.') return false;
      i++;
    }
    int digits = 0;
    for (; i < len && s[i] >= '0' && s[i] <= '9'; i++) {
      if (++digits > 3) return false;
      part[p] = (uint16_t)(part[p] * 10 + (s[i] - '0'));
    }
    if (!digits) return false;
  }
  for (; i < len; i++)
    if (s[i] != ' ' && s[i] != '\t' && s[i] != '\r' && s[i] != '\n') return false;
  out = {part[0], part[1], part[2]};
  return true;
}

bool newer(const Version& a, const Version& b) {
  if (a.major != b.major) return a.major > b.major;
  if (a.minor != b.minor) return a.minor > b.minor;
  return a.patch > b.patch;
}

Version installed() {
  Version v = {0, 0, 0};
  parse(FW_VERSION, strlen(FW_VERSION), v);   // (test_version checks that it parses)
  return v;
}

}  // namespace version
