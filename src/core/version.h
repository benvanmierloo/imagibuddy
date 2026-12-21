#pragma once
#include <stddef.h>
#include <stdint.h>

// The firmware's version and the rule for "a newer one exists" (update-notice D5). Hardware-free, native-tested
// (test_version).

// THE place to bump the version, once per release (docs/development-guide.md "Releasing a version").
#define FW_VERSION "1.1.1"

namespace version {

struct Version { uint16_t major, minor, patch; };   // all zero = none known

// Strict: "1.2.0" = three parts of 1 to 3 digits, then nothing but trailing spaces or line ends. `len` bytes are
// read (no terminator needed). Anything else (empty, "v1.2.0", a web page) is false and leaves `out` alone.
bool parse(const char* s, size_t len, Version& out);

// a is higher than b, by number: major, then minor, then patch (1.10.0 is newer than 1.9.0).
bool newer(const Version& a, const Version& b);

Version installed();   // FW_VERSION, parsed

}  // namespace version
