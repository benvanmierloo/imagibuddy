#pragma once
#include <stdint.h>
#include "../core/setup_rules.h"

class WebServer;

// The setup page's HTTP endpoints (first-time-setup D5, two-step-setup D3/D4). Thin glue: parsing and
// validation live in core/setup_rules (native-tested); this file only moves
// bytes between the WebServer, the settings blob and setup mode.
namespace portal {

struct Net { char ssid[33]; int8_t rssi; bool open; };   // one cached scan result

struct Context {
  bool firstTime;           // "first" vs "settings" in /cfg.json
  bool home;                // served on the home network: behind the code, and no Wi-Fi password in or out
  const char* code;         // home only: the first path segment of every address (setup_rules::CODE_LEN)
  uint8_t step;             // 1 = the page asks only for the Wi-Fi, 2 = the rest
  const char* ssid;         // home: the joined network; own network: what step one's field is filled with
  const Net* nets;          // scan cache, strongest first (own network only)
  const int* netCount;
  void (*requestRescan)();  // POST /scan: setup mode re-scans after the reply has left
  void (*onActivity)();     // a page request: settings-mode timeout, and "the page is open"
  void (*onPageOpened)();   // the page itself was served
  void (*onWifi)(const char* ssid, const char* pass);   // POST /wifi was accepted and answered: try it
  void (*onRewifi)();       // POST /rewifi was answered: back to step one
  void (*fillNetwork)(setup_rules::SetupValues& v);     // before a save: a network that was typed but not joined
  void (*onSaved)();        // after a valid save was written and answered
};

// The pet's own network: / (gzipped page from flash), /cfg.json, /wifi, /save, /scan, /ping, /reset, and the
// captive 302 for everything else. The home network: the same below /<code>/, without /wifi and /scan, with
// /rewifi; every other address gets an empty 404. No answer ever holds the Wi-Fi password.
void begin(WebServer& server, const Context& ctx);

#ifdef DEBUG_KEYS
void debugDryRun();         // parse a good and a bad form through the /save path, no write
void debugSave();           // a Save of a made-up child, as the page sends it (stored)
#endif

}  // namespace portal
