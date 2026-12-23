#pragma once
#include <stdint.h>

// One small HTTPS GET that always ends in time (update-notice D4-D7, real-weather D2): the nightly requests share
// it. Wi-Fi must be connected and LVGL not built yet: TLS needs the heap. Leaves none in use.
namespace https_get {

constexpr uint32_t REQUEST_MS = 18000;   // one request at most, whatever the server does (and up to 2 s to give up)

// url: https://host[:port]/path (a name or an IP address). The answer must be a 200 with a body of 1..bodyMax bytes;
// each byte goes to feed(ctx, c), which returns false to refuse the rest. budgetMs: the time left for it, at most
// REQUEST_MS is used. accept: the Accept header (nullptr = none). tag: for the log ("[tag] ..."). True = the whole body arrived and was fed.
// No certificate check, on purpose: a caller may only use the answer for something harmless when it is forged.
bool get(const char* tag, const char* url, int bodyMax, uint32_t budgetMs, bool (*feed)(void*, char), void* ctx,
         const char* accept = nullptr);

}  // namespace https_get
