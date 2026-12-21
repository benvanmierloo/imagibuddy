#pragma once
#include "../core/version.h"

// The nightly look for a newer version (update-notice D2-D7): one small text file with a version number, read
// while Wi-Fi is on anyway for the nightly time check. It only ever yields three numbers: nothing is downloaded
// or installed, and any failure is the same as "no news".

// Both addresses are compiled in and cannot change on a gifted device: the repo must keep its name (D3).
// UPDATE_URL is https://host[:port]/path (a name or an IP), so a test build can point at another server.
#ifndef UPDATE_URL
#define UPDATE_URL "https://benvanmierloo.github.io/imagibuddy/version.txt"
#endif
#ifndef UPDATE_PAGE
#define UPDATE_PAGE "https://benvanmierloo.github.io/imagibuddy/"
#endif

namespace update_check {

// One request, under 20 s whatever the server does; a valid answer is remembered (NVS "update"/"latest", written
// only when it changed). Wi-Fi must be connected and LVGL not built yet: TLS needs the heap. Leaves none in use.
void fetch();

// The remembered published version, when it is newer than FW_VERSION. NVS is read once, on the first call.
bool available(version::Version& v);

}  // namespace update_check
