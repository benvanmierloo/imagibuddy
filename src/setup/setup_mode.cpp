#include "setup_mode.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <lvgl.h>
#include "src/libs/qrcode/qrcodegen.h"   // LVGL's bundled encoder (LV_USE_QRCODE)
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_mac.h>
#include <esp_system.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <time.h>
#include "care_config.h"
#include "../core/setup_rules.h"
#include "../core/place.h"
#include "../core/sky.h"
#include "../core/text.h"
#include "../core/care.h"
#include "../io/settings.h"
#include "../render/display.h"
#include "../render/draw.h"
#include "../ui/taps.h"
#include "../ui/theme.h"
#include "portal.h"
#include "grownups.h"

// Setup mode has the whole heap to itself (no pose/ball buffers, no scene), so
// its screens are rebuilt on each step (like the picker), not created once.
namespace setupmode {
namespace {

const uint32_t INTENT_SETTINGS = 0x5E771965, INTENT_FIRST = 0x5E77F125;
RTC_NOINIT_ATTR uint32_t s_intent;
// setup-deep-sleep D3/D7: the touch wake armed by the last deep sleep, so the wake can tell a
// tap from a released pressure. RTC_DATA_ATTR: zero at power-on, kept through deep sleep.
enum : uint8_t { EXT1_NONE, EXT1_TOUCH, EXT1_RELEASE };
RTC_DATA_ATTR uint8_t s_ext1Armed = EXT1_NONE;

const int SCR_W = 320, SCR_H = 240;
const uint16_t BG = 0x10A2, BTN = 0x3186, BTN_ON = 0x2B5F, ACCENT = 0xFFE0;
const IPAddress AP_IP(192, 168, 4, 1);
const char* PAGE_URL = "http://192.168.4.1/";
const char ALPHA[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnpqrstuvwxyz23456789";   // no 0/O/1/l/I

using Net = portal::Net;
const int MAX_NETS = 16;
Net* s_nets = nullptr;          // MAX_NETS, allocated in run(): no static RAM on a normal boot
int s_netCount = 0;

Hooks s_hw;
bool s_firstTime = false;
char s_apName[20];
char s_apPass[9];
WebServer* s_server = nullptr;   // built only in setup mode: a normal boot pays nothing
DNSServer* s_dns = nullptr;
uint32_t   s_rescanAt = 0;           // POST /scan: re-scan once the reply has left (0 = none)

enum class Screen : uint8_t { Language, Wait, Join, OpenPage, Message, Failed, HomeCode, Rest, Help };
Screen   s_screen = Screen::Wait;
bool     s_nextTapped = false;
lv_obj_t* s_root = nullptr;
lv_obj_t* s_confirm = nullptr;       // the Later confirm over the current screen (child of s_root)

// two-step-setup D1: the phase, and the one event waiting to move it (core/setup_rules has the table). Buttons and
// web handlers only latch an event: the loop changes the phase, after a reply has left and outside LVGL's callbacks.
using setup_rules::SetupPhase;
using setup_rules::SetupEvent;
SetupPhase s_phase = SetupPhase::Step1;
SetupEvent s_event = SetupEvent::WifiSent;
uint32_t   s_eventAt = 0;            // apply s_event at this millis(); 0 = none
uint32_t   s_saveAt = 0;             // a Save was stored: close and restart at this millis(); 0 = none
char       s_ssid[33], s_pass[65];   // the network being tried, or joined, in this setup (RAM until it was joined)
char       s_code[setup_rules::CODE_LEN + 1];   // the first part of the page's address on the home network (D3)

void fire(SetupEvent e, uint32_t inMs = 0) {
  s_event = e;
  s_eventAt = millis() + inMs;
  if (!s_eventAt) s_eventAt = 1;
}
bool ownNetwork() { return s_phase == SetupPhase::Step1 || s_phase == SetupPhase::Offline; }
bool homeNetwork() { return s_phase == SetupPhase::Step2 || s_phase == SetupPhase::Help; }

// D13: settings mode returns to the pet after 10 min with no touch or BOOT press; first-time
// setup never times out but deep-sleeps after 5 min with no touch, BOOT press or joined phone
// (setup-deep-sleep D4, SETUP_SLEEP_MS in setup_rules.h). Both dim the backlight after 2 min.
#ifndef SETTINGS_IDLE_MS
#define SETTINGS_IDLE_MS (10UL * 60 * 1000)
#endif
uint32_t s_idleLimit = SETTINGS_IDLE_MS;
uint32_t s_sleepLimit = SETUP_SLEEP_MS;   // runtime, so the DEBUG_KEYS `i` key can shorten it
uint32_t s_lastActivity = 0;               // a touch or a BOOT press: undims, restarts both timeouts
uint32_t s_lastPhone = 0;                  // a phone was last joined, or its page open (pollStations): defers sleep only
uint32_t s_lastRequest = 0;                // the page on the home network was last heard from (D7)
bool     s_pageHeard = false;              // ... since the server started there
bool     s_dimmed = false;
bool     s_touchDown = false;

void activity() {
  s_lastActivity = millis();
  if (s_dimmed) { s_dimmed = false; if (s_hw.backlight) s_hw.backlight(255); }
}
void pageActivity() {                      // a request from the page itself, never a stranger's or a captive probe
  activity();
  s_lastRequest = s_lastActivity;
  s_pageHeard = true;
}
lv_obj_t* s_btnNl = nullptr;
lv_obj_t* s_btnEn = nullptr;
lv_obj_t* s_nextLbl = nullptr;

void logHeap(const char* tag) {
  Serial.printf("[heap] setup %s: free=%u largest8bit=%u minfree=%u\n", tag, (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), (unsigned)ESP.getMinFreeHeap());
}

// --- scan cache (D4): SSID + RSSI + open, deduplicated, strongest first ---
void collectScan(int n) {
  s_netCount = 0;
  for (int i = 0; i < n; i++) {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty() || ssid.length() > 32) continue;   // hidden networks are typed on the page
    const int8_t rssi = (int8_t)WiFi.RSSI(i);
    const bool open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    int at = -1;
    for (int j = 0; j < s_netCount; j++) if (ssid == s_nets[j].ssid) { at = j; break; }
    if (at >= 0) { if (rssi > s_nets[at].rssi) { s_nets[at].rssi = rssi; s_nets[at].open = open; } continue; }
    if (s_netCount < MAX_NETS) at = s_netCount++;
    else {                                                // full: replace the weakest if stronger
      int weakest = 0;
      for (int j = 1; j < s_netCount; j++) if (s_nets[j].rssi < s_nets[weakest].rssi) weakest = j;
      if (rssi <= s_nets[weakest].rssi) continue;
      at = weakest;
    }
    strlcpy(s_nets[at].ssid, ssid.c_str(), sizeof(s_nets[at].ssid));
    s_nets[at].rssi = rssi;
    s_nets[at].open = open;
  }
  for (int i = 1; i < s_netCount; i++)                    // insertion sort, strongest first
    for (int j = i; j > 0 && s_nets[j].rssi > s_nets[j - 1].rssi; j--) { const Net t = s_nets[j]; s_nets[j] = s_nets[j - 1]; s_nets[j - 1] = t; }
  WiFi.scanDelete();
  Serial.printf("[setup] scan: %d networks (%d raw)\n", s_netCount, n);
}

void rescan() {   // D4: re-scan in AP+STA (may briefly drop a phone), then back to AP only
  WiFi.mode(WIFI_AP_STA);
  collectScan(WiFi.scanNetworks(false));
  WiFi.mode(WIFI_AP);
  Serial.printf("[setup] AP after rescan: %s stations=%d\n", WiFi.softAPSSID().c_str(), WiFi.softAPgetStationNum());
  logHeap("rescan");
}

// --- access point (D4): ImagiBuddy-XXXX, WPA2, fresh random password, 2 clients; and the home page's code ---
void makeIdentity() {
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  snprintf(s_apName, sizeof(s_apName), "ImagiBuddy-%02X%02X", mac[4], mac[5]);
  for (int i = 0; i < 8; i++) s_apPass[i] = ALPHA[esp_random() % (sizeof(ALPHA) - 1)];
  s_apPass[8] = 0;
  for (int i = 0; i < setup_rules::CODE_LEN; i++) s_code[i] = ALPHA[esp_random() % (sizeof(ALPHA) - 1)];
  s_code[setup_rules::CODE_LEN] = 0;
}

bool startAp() {
  WiFi.mode(WIFI_AP);
  // DNS = the device, offered over DHCP: without it the phone's connectivity check never
  // reaches the captive DNS (no "sign in to network"). Leases from .2.
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2), AP_IP);
  const bool ok = WiFi.softAP(s_apName, s_apPass, 1, 0, 2);
  Serial.printf("[setup] AP %s pw %s: %s\n", s_apName, s_apPass, ok ? "up" : "FAILED");
  // DHCP option 114 (RFC 8910): Android 11+ / iOS 14+ learn the page address on join and offer
  // "sign in to network", which opens over this Wi-Fi. Typed into Chrome, 192.168.4.1 goes out
  // over mobile data instead (the AP has no internet) and loads forever.
  if (ok) Serial.printf("[setup] DHCP captive portal URI: %s\n", WiFi.AP.enableDhcpCaptivePortal() ? "on" : "FAILED");
  logHeap("ap");
  return ok;
}

void onSaved();
void onPageOpened();

void onWifiForm(const char* ssid, const char* pass) {   // step one was accepted: try it once the reply has left
  strlcpy(s_ssid, ssid, sizeof(s_ssid));
  strlcpy(s_pass, pass, sizeof(s_pass));
  fire(SetupEvent::WifiSent, 1000);
}

// A Save on the own network after a failed join keeps the network that was typed (the router may be off).
void fillNetwork(setup_rules::SetupValues& v) {
  if (s_phase != SetupPhase::Offline || !s_ssid[0]) return;
  strlcpy(v.ssid, s_ssid, sizeof(v.ssid));
  strlcpy(v.pass, s_pass, sizeof(v.pass));
}

// The page on this phase's network: the own one with the captive DNS, or the home one behind the code.
void startServer() {
  const bool home = homeNetwork();
  if (!home) {
    s_dns = new DNSServer();
    s_dns->setErrorReplyCode(DNSReplyCode::NoError);
    s_dns->start(53, "*", AP_IP);                         // every name -> the device (captive)
  }
  s_server = new WebServer(80);
  portal::Context ctx = {};
  ctx.firstTime = s_firstTime;
  ctx.home = home;
  ctx.code = s_code;
  ctx.step = s_phase == SetupPhase::Step1 ? 1 : 2;
  ctx.ssid = s_ssid;
  ctx.nets = s_nets;
  ctx.netCount = &s_netCount;
  ctx.requestRescan = [] { s_rescanAt = millis() + 300; if (!s_rescanAt) s_rescanAt = 1; };
  ctx.onActivity = pageActivity;
  ctx.onPageOpened = onPageOpened;
  ctx.onWifi = onWifiForm;
  ctx.onRewifi = [] { fire(SetupEvent::ChangeWifi, 1000); };
  ctx.fillNetwork = fillNetwork;
  ctx.onSaved = onSaved;
  portal::begin(*s_server, ctx);
  s_server->begin();
  s_pageHeard = false;
  logHeap("server");
}

// --- screens ---// --- screens ---
lv_obj_t* label(lv_obj_t* parent, const char* text, const lv_font_t* font = &fredoka_14,
                uint16_t color = 0xFFFF) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, draw::col(color), 0);
  return l;
}

lv_obj_t* button(lv_obj_t* parent, int x, int y, int w, int h, const char* text, lv_event_cb_t cb, void* ud) {
  lv_obj_t* b = draw::obj(parent, x, y, w, h);
  lv_obj_set_flag(b, LV_OBJ_FLAG_CLICKABLE, true);
  lv_obj_set_style_radius(b, 8, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, draw::col(BTN), 0);
  lv_obj_set_style_border_color(b, draw::col(0xFFFF), 0);
  lv_obj_set_style_border_width(b, 0, 0);
  lv_obj_set_style_bg_color(b, lv_color_lighten(draw::col(BTN), LV_OPA_30), LV_STATE_PRESSED);
  taps::onTap(b, cb, ud);   // on lift; sliding off cancels (safer-choices D1)
  lv_obj_t* l = label(b, text);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_set_width(l, w - 10);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  return b;
}

#ifdef DEBUG_KEYS
bool s_screenNew = false;            // for dumpNewScreen()
#endif
lv_obj_t* newScreen(Screen s) {
#ifdef DEBUG_KEYS
  s_screenNew = true;
#endif
  if (s_root) lv_obj_delete(s_root);
  s_confirm = nullptr;
  s_root = draw::obj(lv_screen_active(), 0, 0, SCR_W, SCR_H);
  lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_root, draw::col(BG), 0);
  lv_obj_t* t = label(s_root, "ImagiBuddy", &fredoka_14, ACCENT);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 8);
  s_screen = s;
  return s_root;
}

void showLangChoice() {
  const bool en = language() == Lang::EN;
  lv_obj_set_style_border_width(s_btnNl, en ? 0 : 3, 0);
  lv_obj_set_style_bg_color(s_btnNl, draw::col(en ? BTN : BTN_ON), 0);
  lv_obj_set_style_border_width(s_btnEn, en ? 3 : 0, 0);
  lv_obj_set_style_bg_color(s_btnEn, draw::col(en ? BTN_ON : BTN), 0);
  lv_label_set_text(s_nextLbl, tr(TextId::SetupNext));
}

void chooseLang(Lang l) {
  setLanguage(l);
  showLangChoice();
  Serial.printf("[setup] language %s\n", l == Lang::EN ? "EN" : "NL");
}

void onLang(lv_event_t* e) { chooseLang((Lang)(intptr_t)lv_event_get_user_data(e)); }
void onNext(lv_event_t*) { s_nextTapped = true; }

// D12: the only screen before a language is known; each name in its own language.
void buildLanguageScreen() {
  lv_obj_t* r = newScreen(Screen::Language);
  s_btnNl = button(r, 60, 50, 200, 48, "Nederlands", onLang, (void*)(intptr_t)Lang::NL);
  s_btnEn = button(r, 60, 110, 200, 48, "English", onLang, (void*)(intptr_t)Lang::EN);
  lv_obj_t* next = button(r, 110, 182, 100, 42, "", onNext, nullptr);
  s_nextLbl = lv_obj_get_child(next, 0);
  showLangChoice();
}

void buildWaitScreen() {
  lv_obj_t* r = newScreen(Screen::Wait);
  lv_obj_center(label(r, tr(TextId::SetupWait)));
}

// The QR is drawn, not an image: lv_qrcode makes a 1-bit (I1) canvas, and this build draws
// neither I1 nor the 32-bit image it would decode to (lv_conf.h; 140x140x4 = 78 KB anyway),
// so the widget showed nothing. LVGL's encoder fills one small static buffer (one QR on
// screen at a time) and a custom draw paints white + black runs of whole-pixel modules.
constexpr int QR_BOX = 140, QR_MAXVER = 6;   // 41 modules: the Wi-Fi join text needs version 3-4
uint8_t s_qr[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_MAXVER)];
uint8_t s_qrTmp[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_MAXVER)];
bool s_qrOk = false;

void drawQr(lv_event_t* e) {
  DrawCtx dc = draw::ctx(e);
  lv_area_t a;
  lv_obj_get_coords(static_cast<lv_obj_t*>(lv_event_get_target(e)), &a);
  draw::fillRect(dc, a.x1, a.y1, QR_BOX, QR_BOX, 0xFFFF);
  if (!s_qrOk) return;
  const int n = qrcodegen_getSize(s_qr);
  const int px = QR_BOX / (n + 4);                       // whole pixels per module; the white box leaves >= 2 modules round it
  const int x0 = a.x1 + (QR_BOX - n * px) / 2, y0 = a.y1 + (QR_BOX - n * px) / 2;
  for (int y = 0; y < n; y++) {
    if (!draw::visible(dc, x0, y0 + y * px, n * px, px)) continue;
    for (int x = 0; x < n;) {
      if (!qrcodegen_getModule(s_qr, x, y)) { x++; continue; }
      int run = 1;
      while (x + run < n && qrcodegen_getModule(s_qr, x + run, y)) run++;
      draw::fillRect(dc, x0 + x * px, y0 + y * px, run * px, px, 0x0000);
      x += run;
    }
  }
}

lv_obj_t* qr(lv_obj_t* parent, const char* data) {
  s_qrOk = qrcodegen_encodeText(data, s_qrTmp, s_qr, qrcodegen_Ecc_MEDIUM, 1, QR_MAXVER,
                                qrcodegen_Mask_AUTO, true);
  if (!s_qrOk) Serial.println("[setup] QR encode FAILED");
  else Serial.printf("[setup] QR %d modules\n", qrcodegen_getSize(s_qr));
  return draw::obj(parent, 10, 40, QR_BOX, QR_BOX, drawQr);
}

lv_obj_t* column(lv_obj_t* parent) {
  lv_obj_t* c = draw::obj(parent, 160, 36, 152, 196);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(c, 4, 0);
  return c;
}

lv_obj_t* wrapped(lv_obj_t* parent, const char* text, const lv_font_t* font = &fredoka_12,
                  uint16_t color = 0xFFFF, int width = 152) {
  lv_obj_t* l = label(parent, text, font, color);
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_set_width(l, width);
  return l;
}

[[noreturn]] void later();
void closeConfirm() { if (s_confirm) { lv_obj_delete(s_confirm); s_confirm = nullptr; Serial.println("[setup] confirm closed"); } }
void onLaterYes(lv_event_t*) { later(); }
void onConfirmCancel(lv_event_t*) { closeConfirm(); }

// D1: "Later" (first-time setup only) asks first, over the current screen. With a joined Wi-Fi the pet has a clock.
void openLaterConfirm() {
  if (s_confirm || !s_firstTime) return;
  s_confirm = draw::obj(s_root, 0, 0, SCR_W, SCR_H);
  lv_obj_set_flag(s_confirm, LV_OBJ_FLAG_CLICKABLE, true);   // absorbs taps on the screen below
  lv_obj_set_style_bg_opa(s_confirm, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_confirm, draw::col(BG), 0);
  lv_obj_t* t = label(s_confirm, tr(homeNetwork() ? TextId::SetupLaterAskClock : TextId::SetupLaterAsk));
  lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_set_width(t, 280);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 40);
  button(s_confirm, 40, 170, 110, 44, tr(TextId::SetupCancel), onConfirmCancel, nullptr);   // no left, yes right (safer-choices D4)
  lv_obj_t* yes = button(s_confirm, 170, 170, 110, 44, tr(TextId::SetupYes), onLaterYes, nullptr);
  lv_obj_set_style_bg_color(yes, theme::col(theme::MINT_DEEP), 0);
  lv_obj_set_style_bg_color(yes, theme::col(theme::MINT_DARK), LV_STATE_PRESSED);
  Serial.println("[setup] screen: later confirm");
}
void onLater(lv_event_t*) { openLaterConfirm(); }

void onBack(lv_event_t*) { Serial.println("[setup] back to my pet"); restartInto(Intent::None); }

// Under the QR: "Later" in first-time setup, "Back to my pet" in settings mode (D13).
void cornerButton(lv_obj_t* r) {
  if (s_firstTime) button(r, 30, 192, 100, 38, tr(TextId::SetupLater), onLater, nullptr);
  else button(r, 10, 190, 140, 44, tr(TextId::SetupBack), onBack, nullptr);
}

// D1 step 2: the Wi-Fi join QR, the name + password in text, 3 numbered steps.
void buildJoinScreen() {
  lv_obj_t* r = newScreen(Screen::Join);
  char join[96];
  snprintf(join, sizeof(join), "WIFI:T:WPA;S:%s;P:%s;;", s_apName, s_apPass);
  qr(r, join);
  lv_obj_t* c = column(r);
  wrapped(c, tr(TextId::SetupJoin1));
  wrapped(c, tr(TextId::SetupJoin2));
  wrapped(c, s_apName, &fredoka_14, ACCENT);
  wrapped(c, tr(TextId::SetupPassword));
  wrapped(c, s_apPass, &fredoka_14, ACCENT);
  wrapped(c, tr(TextId::SetupJoin3));
  cornerButton(r);
  Serial.println("[setup] screen: join");
}

// D1 step 3: a phone joined -> the page's address and a URL QR.
void buildOpenPageScreen() {
  lv_obj_t* r = newScreen(Screen::OpenPage);
  qr(r, PAGE_URL);
  lv_obj_t* c = column(r);
  wrapped(c, tr(TextId::SetupOpenPage), &fredoka_14);
  wrapped(c, "192.168.4.1", &fredoka_14, ACCENT);
  wrapped(c, tr(TextId::SetupDataHint));
  cornerButton(r);
  Serial.println("[setup] screen: open page");
}

// Step two (D6): under both of its screens, "Later" / "Back to my pet" and "Not working?".
void step2Buttons(lv_obj_t* r) {
  if (s_firstTime) button(r, 10, 190, 140, 44, tr(TextId::SetupLater), onLater, nullptr);
  else button(r, 10, 190, 140, 44, tr(TextId::SetupBack), onBack, nullptr);
  button(r, 165, 190, 145, 44, tr(TextId::SetupNotWorking), [](lv_event_t*) { fire(SetupEvent::NotWorking); }, nullptr);
}

// The home network joined: its name, and the page's address there as a QR code and as text.
void buildHomeCodeScreen() {
  lv_obj_t* r = newScreen(Screen::HomeCode);
  char addr[40], url[48];
  snprintf(addr, sizeof(addr), "%s/%s", WiFi.localIP().toString().c_str(), s_code);
  snprintf(url, sizeof(url), "http://%s/", addr);
  qr(r, url);
  lv_obj_t* c = column(r);
  wrapped(c, tr(s_firstTime ? TextId::SetupConnected : TextId::SetupSettings), &fredoka_14);
  wrapped(c, tr(TextId::SetupHomeWifi));
  lv_obj_t* net = wrapped(c, s_ssid, &fredoka_14, ACCENT);
  lv_label_set_long_mode(net, LV_LABEL_LONG_MODE_DOTS);   // one line, cut cleanly: a name has up to 32 characters
  lv_obj_set_height(net, lv_font_get_line_height(&fredoka_14));
  wrapped(c, tr(s_firstTime ? TextId::SetupScanStep2 : TextId::SetupScanThen));
  wrapped(c, tr(TextId::SetupOrType));
  wrapped(c, addr, &fredoka_12, ACCENT);
  step2Buttons(r);
  Serial.printf("[setup] screen: step two, page at %s\n", addr);
}

// The page is open on the phone.
void buildRestScreen() {
  lv_obj_t* r = newScreen(Screen::Rest);
  lv_obj_align(label(r, tr(s_firstTime ? TextId::SetupStep2 : TextId::SetupSettings), &fredoka_14, 0xBDF7), LV_ALIGN_TOP_MID, 0, 74);
  lv_obj_t* l = label(r, tr(TextId::SetupRest));
  lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_set_width(l, 280);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 102);
  step2Buttons(r);
  Serial.println("[setup] screen: the rest on the phone");
}

// The backlight comes on once, after the first frame is drawn (power-saving D8): displayBegin()
// leaves it at 0 and TFT_eSPI no longer touches it. Called after every lv_timer_handler().
bool s_lit = false;
void lightAfterFirstFrame() {
  if (s_lit) return;
  s_lit = true;
  lv_refr_now(nullptr);
  if (s_hw.backlight) s_hw.backlight(s_dimmed ? 28 : 255);
}

// Pump LVGL (and the servers once they exist) for a while: keeps screens drawn
// during blocking steps.
#ifdef DEBUG_KEYS
bool s_dumpEach = false;             // `P`: a picture of every new screen, also of those no key can reach in time
void dumpNewScreen() {
  if (!s_screenNew) return;
  s_screenNew = false;
  if (s_dumpEach) display::dump();
}
#else
void dumpNewScreen() {}
#endif

void pump(uint32_t ms) {
  const uint32_t t0 = millis();
  do { lv_timer_handler(); lightAfterFirstFrame(); dumpNewScreen(); delay(5); } while (millis() - t0 < ms);
}

// A centred message: line, accent line (e.g. the network), optional small line.
lv_obj_t* buildMessage(const char* l1, const char* accent = nullptr, const char* l3 = nullptr,
                       Screen kind = Screen::Message) {
  lv_obj_t* r = newScreen(kind);
  lv_obj_t* c = draw::obj(r, 20, 40, SCR_W - 40, 130);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(c, 6, 0);
  const char* lines[3] = {l1, accent, l3};
  for (int i = 0; i < 3; i++) {
    if (!lines[i]) continue;
    lv_obj_t* l = label(c, lines[i], i == 2 ? &fredoka_12 : &fredoka_14, i == 1 ? ACCENT : 0xFFFF);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_width(l, SCR_W - 40);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  }
  return r;
}

// The servers and the radio off, whichever network they were on.
void stopNetwork() {
  if (s_dns) { s_dns->stop(); delete s_dns; s_dns = nullptr; }
  if (s_server) { s_server->stop(); delete s_server; s_server = nullptr; }
  if (WiFi.getMode() & WIFI_MODE_AP) WiFi.softAPdisconnect(true);   // (it would bring an AP up just to drop it)
  if (WiFi.getMode() & WIFI_MODE_STA) WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  logHeap("network off");
}

// setup-deep-sleep D1-D3: deep sleep; the wake is a fresh boot (the boot gate decides again).
// Also safe on the language screen: it has no server, DNS or AP, only STA for the scan.
[[noreturn]] void deepSleep(const char* why) {
  // D2 step 1: the portal and the radio.
  stopNetwork();
  // Step 2: backlight, then the panel (invariant: panel commands stay in render/display).
  if (s_hw.backlight) s_hw.backlight(0);
  if (s_hw.panelSleep) s_hw.panelSleep();
  // Step 3: hold the outputs off through deep sleep. GPIO21 leaves LEDC first, so the held
  // level is a plain GPIO low, not a PWM output that stops with the digital domain.
  ledcDetach(TFT_BL);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, LOW);
  gpio_hold_en((gpio_num_t)TFT_BL);
  static const uint8_t OFF_HIGH[] = {22, 16, 17, 4};   // RGB LED (common anode) + AUDIO_EN: high = off
  for (uint8_t p : OFF_HIGH) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); gpio_hold_en((gpio_num_t)p); }
  gpio_deep_sleep_hold_en();
  // GPIO16/17 (green, blue) sit in the VDD_SDIO power domain, which deep sleep switches off by default:
  // the held high then collapses to ~0 V and the green glows through it. Keep VDD_SDIO up (the flash
  // stays in standby on it, tens of uA) so those holds really stay high.
  esp_sleep_pd_config(ESP_PD_DOMAIN_VDDSDIO, ESP_PD_OPTION_ON);
  // Step 4 / D3: BOOT on ext0 (low; the digital pull-up is off in deep sleep, so the RTC one).
  // Touch on ext1, which on the classic ESP32 only has ALL_LOW / ANY_HIGH: armed for a tap if
  // PENIRQ is high now, else for the release. The XPT2046 needs nothing: every library read
  // ends on 0xD0 (power-down, PENIRQ enabled), as for the pet's light sleep.
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_err_t e0 = esp_sleep_enable_ext0_wakeup(GPIO_NUM_0, 0);
  rtc_gpio_pullup_en(GPIO_NUM_0);
  rtc_gpio_pulldown_dis(GPIO_NUM_0);
  const bool penUp = gpio_get_level(GPIO_NUM_36) == 1;
  esp_err_t e1 = esp_sleep_enable_ext1_wakeup_io(1ULL << GPIO_NUM_36, penUp ? ESP_EXT1_WAKEUP_ALL_LOW : ESP_EXT1_WAKEUP_ANY_HIGH);
  if (e0 != ESP_OK || e1 != ESP_OK) Serial.printf("[setup] deep sleep: wake arm FAILED (ext0 %d, ext1 %d)\n", (int)e0, (int)e1);
  s_ext1Armed = penUp ? EXT1_TOUCH : EXT1_RELEASE;
  Serial.printf("[setup] deep sleep (%s): touch %s\n", why, penUp ? "armed" : "on release");
  Serial.flush();
  esp_deep_sleep_start();
}

// setup-deep-sleep D7: what woke a deep sleep (a non-deep-sleep boot logs nothing).
void logWake() {
  if (esp_reset_reason() != ESP_RST_DEEPSLEEP) return;
  const uint32_t c = esp_sleep_get_wakeup_causes();   // a bitmap (IDF 6: ..._cause() is deprecated)
  const bool boot = c & (1UL << ESP_SLEEP_WAKEUP_EXT0), touch = c & (1UL << ESP_SLEEP_WAKEUP_EXT1);
  if (!boot && !touch) return;
  Serial.printf("[setup] woke from deep sleep (%s)\n", boot ? "boot"
                : s_ext1Armed == EXT1_RELEASE ? "touch released" : "touch");
}

bool clockKnown(struct tm& lt) {   // just synced, or kept through a restart
  const time_t t = time(nullptr);
  localtime_r(&t, &lt);
  return t >= care::CATCHUP_MIN_VALID_UTC;
}

void setZone() {
  const char* tz = settings::values().tzPosix;
  setenv("TZ", *tz ? tz : setup_rules::BRUSSELS_TZ, 1);
  tzset();
}

// D1 `Trying`: the servers are gone; join s_ssid in STA mode (15 s). A network that works is stored at once (D2),
// and the time sync starts: it answers while the page is being filled in.
bool joinHome() {
  buildMessage(tr(TextId::SetupJoining), s_ssid);
  pump(50);
  stopNetwork();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(s_ssid, s_pass);
  Serial.println("[setup] joining ...");
  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) pump(100);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("[setup] join FAILED (status %d)\n", (int)WiFi.status());
    stopNetwork();
    return false;
  }
  Serial.printf("[setup] joined after %u ms\n", (unsigned)(millis() - t0));
  settings::saveNetwork(s_ssid, s_pass);
  const char* tz = settings::values().tzPosix;
  configTzTime(*tz ? tz : setup_rules::BRUSSELS_TZ, "pool.ntp.org", "time.nist.gov");
  logHeap("joined");
  return true;
}

void buildFailedScreen() {
  lv_obj_t* r = buildMessage(tr(TextId::SetupFailed), s_ssid, tr(TextId::SetupFailHint), Screen::Failed);
  button(r, 10, 178, 145, 52, tr(TextId::SetupFix), [](lv_event_t*) { fire(SetupEvent::FixWifi); }, nullptr);
  button(r, 165, 178, 145, 52, tr(TextId::SetupOffline), [](lv_event_t*) { fire(SetupEvent::GoOffline); }, nullptr);
  Serial.println("[setup] screen: failed");
}

void buildHelpScreen() {
  lv_obj_t* r = buildMessage(tr(TextId::SetupNotWorking), nullptr, nullptr, Screen::Help);
  lv_obj_t* c = lv_obj_get_child(r, 1);        // buildMessage's column, after the title
  const struct { TextId t; uint16_t col; } lines[] = {{TextId::SetupHelpWhy, 0xFFFF}, {TextId::SetupHelpOwn, 0xBDF7}};
  for (const auto& x : lines) lv_obj_set_style_text_align(wrapped(c, tr(x.t), &fredoka_12, x.col, SCR_W - 40), LV_TEXT_ALIGN_CENTER, 0);
  button(r, 10, 178, 145, 52, tr(TextId::SetupTryAgain), [](lv_event_t*) { fire(SetupEvent::TryAgain); }, nullptr);
  button(r, 165, 178, 145, 52, tr(TextId::SetupNoInternet), [](lv_event_t*) { fire(SetupEvent::GoOffline); }, nullptr);
  Serial.println("[setup] screen: help");
}

// The networks nearby for step one: the scan started at boot, or a new one (the radio must be in STA mode for it).
void scanNow() {
  buildWaitScreen();
  pump(30);
  if (WiFi.scanComplete() == WIFI_SCAN_FAILED) { WiFi.mode(WIFI_STA); WiFi.scanNetworks(true); }
  int n;
  while ((n = WiFi.scanComplete()) == WIFI_SCAN_RUNNING) pump(50);
  collectScan(n > 0 ? n : 0);
  logHeap("scan");
}

const char* const PHASE_NAMES[] = {"step one", "trying", "step two", "help", "failed", "offline"};   // SetupPhase order

// Change to a phase: its network, its page and its screen. `Trying` passes straight on to what the join gave.
void enter(SetupPhase p) {
  const bool wasHome = homeNetwork() && s_server;
  s_phase = p;
  Serial.printf("[setup] phase: %s\n", PHASE_NAMES[(int)p]);
  if (p == SetupPhase::Trying) {
    const bool ok = joinHome();
    p = s_phase = setup_rules::setupNext(p, ok ? SetupEvent::Joined : SetupEvent::JoinFailed);
    Serial.printf("[setup] phase: %s\n", PHASE_NAMES[(int)p]);
    s_lastPhone = millis();                // the wait was not idle time
    activity();
  }
  switch (p) {
    case SetupPhase::Step1:
    case SetupPhase::Offline:
      if (s_server) stopNetwork();
      if (p == SetupPhase::Step1) scanNow();
      if (!startAp()) { pump(500); esp_restart(); }   // nothing to offer without the AP: try again
      startServer();
      buildJoinScreen();
      break;
    case SetupPhase::Step2:
      if (!wasHome) startServer();         // coming back from the help screen, the page never stopped
      buildHomeCodeScreen();
      break;
    case SetupPhase::Help:   buildHelpScreen(); break;
    case SetupPhase::Failed: buildFailedScreen(); break;
    case SetupPhase::Trying: break;        // never: it passed on above
  }
  logHeap("phase");
}

// portal::Context::onPageOpened: the phone made it (D6). The code comes back through "Not working?".
void onPageOpened() {
  if (!homeNetwork() || s_eventAt) return;
  s_phase = SetupPhase::Step2;             // (also from the help screen)
  if (s_screen != Screen::Rest) buildRestScreen();
}

// portal::Context::onSaved: runs inside handleClient(), so only latch it; the loop
// closes the page once the reply has left (~1 s).
void onSaved() {
  s_eventAt = 0;
  s_saveAt = millis() + 1000;
  if (!s_saveAt) s_saveAt = 1;
}

// Everything is stored and the Wi-Fi was checked before the page asked for it: say so, with the time as a check
// of the time zone (D6), and go to the pet.
void finishSave() {
  stopNetwork();
  setZone();
  setLanguage(settings::language() == UI_LANG_EN ? Lang::EN : Lang::NL);   // the page may just have changed it
  struct tm lt;
  char when[24] = "";
  if (clockKnown(lt)) snprintf(when, sizeof(when), "%s %02d:%02d", tr(TextId::SetupTimeIs), lt.tm_hour, lt.tm_min);
  // With a home town: its name (when the font has every letter) and today's sun times (real-weather D7).
  const place::Place& town = settings::town();
  const char* accent = *when ? when : nullptr;
  char rest[96], sun[40] = "";
  if (town.country[0] && *when) {
    int rise, set;
    solarTimes(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, settings::lat(), settings::lon(), tzOffsetMinutes(), rise, set);
    snprintf(sun, sizeof(sun), tr(TextId::SetupSun), rise / 60, rise % 60, set / 60, set % 60);
  }
  const bool named = town.country[0] && place::drawable(town.name);
  if (named) accent = town.name;
  snprintf(rest, sizeof(rest), "%s%s%s%s%s", named ? when : "", named && *when ? "\n" : "", sun, *sun ? "\n" : "", tr(TextId::SetupRestarting));
  Serial.printf("[setup] done, time %s%s%s\n", *when ? when : "unknown", *sun ? ", " : "", sun);
  logHeap("done");
  buildMessage(tr(TextId::SetupDone), accent, rest);
  pump(3000);
  restartInto(Intent::None);
}

void touchRead(lv_indev_t*, lv_indev_data_t* d) {
  static int x = 0, y = 0;
  const bool down = s_hw.touchPoint(x, y);
  // Activity at the press, not while held (setup-deep-sleep D3/D4): pressure resting on the
  // screen in a wrapped box must not keep setup mode awake; it sleeps armed for the release.
  if (down && !s_touchDown) activity();
  s_touchDown = down;
  d->point.x = x;
  d->point.y = y;
  d->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void pollStations() {
  static uint32_t next = 0;
  const uint32_t now = millis();
  if ((int32_t)(now - next) < 0) return;
  next = now + 500;
  if (homeNetwork()) {   // D7: no station to count there, so the page's own requests say that it is open
    if (s_pageHeard) s_lastPhone = setup_rules::pageOpenStamp(now, s_lastRequest);
    return;
  }
  if (!ownNetwork()) return;
  const int n = WiFi.softAPgetStationNum();
  if (n > 0) s_lastPhone = now;   // not activity(): a joined phone neither undims nor feeds settings mode's timeout
  if (s_screen == Screen::Join && n > 0) { Serial.printf("[setup] phone joined (%d)\n", n); buildOpenPageScreen(); logHeap("phone joined"); }
  else if (s_screen == Screen::OpenPage && n == 0) { Serial.println("[setup] no phone"); buildJoinScreen(); }
}

// A network is being tried, or a save or a change of phase is about to happen: nothing may cut it short (D4).
bool busy() { return s_phase == SetupPhase::Trying || s_saveAt != 0 || s_eventAt != 0; }

void serialKeys() {
#ifdef DEBUG_KEYS
  while (Serial.available()) {
    const int c = Serial.read();
    if (c == 'h') logHeap("probe");
    else if (c == 'P') { s_dumpEach = !s_dumpEach; Serial.printf("[setup] DEBUG_KEYS P: pictures %s\n", s_dumpEach ? "on" : "off"); }
    else if (c == '8' && (s_phase == SetupPhase::Step1 || homeNetwork()) && s_server) {   // the longest network name there is
      static const char LONG_SSID[] = "Familie Vandenbroucke-Wijnants 5";
      static_assert(sizeof(LONG_SSID) == 33, "32 characters");
      if (homeNetwork()) { strlcpy(s_ssid, LONG_SSID, sizeof(s_ssid)); enter(s_phase); }
      else onWifiForm(LONG_SSID, "not-the-password-0");
    }
    else if (c == 'p') { lv_timer_handler(); display::dump(); }   // a picture of the screen, over serial
    else if (c == 'S') deepSleep("debug");    // deep sleep now, on any screen (the language one too): pressure checks
    else if (c == 'E' && s_screen == Screen::Language) chooseLang(Lang::EN);
    else if (c == 'N' && s_screen == Screen::Language) chooseLang(Lang::NL);
    else if (c == 'n' && s_screen == Screen::Language) s_nextTapped = true;
    else if (c == 'r' && s_server && ownNetwork()) rescan();
    else if (c == 'z' && s_server) portal::debugDryRun();
    // Without a phone: 1-6 = a phase (step one, join the stored network, step two, help, failed, offline), 7 = the
    // screen of an open page, x = step one sent with a wrong password (RAM only), w = the page asks for another Wi-Fi.
    else if (s_server && s_phase == SetupPhase::Step1 && c == 'x') onWifiForm(settings::values().ssid, "not-the-password-0");
    else if (s_server && c == 'V') portal::debugSave();         // V = a Save of a made-up child
    else if (homeNetwork() && c == 'w') fire(SetupEvent::ChangeWifi);
    else if (c >= '1' && c <= '6' && s_screen != Screen::Language && !busy()) {
      SetupPhase p = (SetupPhase)(c - '1');
      const bool needsHome = p == SetupPhase::Step2 || p == SetupPhase::Help;
      if (needsHome && !homeNetwork()) p = SetupPhase::Trying;    // only a join leads there
      if (p == SetupPhase::Trying) { strlcpy(s_ssid, settings::values().ssid, sizeof(s_ssid)); strlcpy(s_pass, settings::values().pass, sizeof(s_pass)); }
      enter(p);
    }
    else if (c == '7' && homeNetwork()) onPageOpened();
    else if (c == 'f' && s_phase == SetupPhase::Failed) fire(SetupEvent::FixWifi);
    else if (c == 'o' && (s_phase == SetupPhase::Failed || s_phase == SetupPhase::Help)) fire(SetupEvent::GoOffline);
    else if (c == 'l' && s_server) openLaterConfirm();
    else if (c == 'y' && s_confirm) later();
    else if (c == 'C' && s_confirm) closeConfirm();
    else if (grownups::debugKey(c)) {}        // T virtual BOOT, C cancel the erase screen
    else if (c == 'b' && !s_firstTime) { Serial.println("[setup] DEBUG_KEYS b: back to my pet"); restartInto(Intent::None); }
    else if (c == 'i') { s_idleLimit = s_sleepLimit = 60000; Serial.println("[setup] DEBUG_KEYS i: settings timeout 60 s, setup sleep 60 s"); }
    // D14 without a phone: as a settings-mode Save of the unchanged values with holiday
    // mode ticked (flag set, restart into the pet).
    else if (c == 'Z' && !s_firstTime && s_server) {
      settings::setHolidayPending(true);
      Serial.println("[setup] DEBUG_KEYS Z: saved with holiday mode");
      onSaved();
    }
    else if (c == 'u') { settings::setComplete(false); Serial.println("[setup] DEBUG_KEYS u: complete cleared"); Serial.flush(); esp_restart(); }
    else if (c == 'X') { settings::forget(); Serial.flush(); esp_restart(); }
    else if (c == 'q') { Serial.println("[setup] DEBUG_KEYS q: restart"); Serial.flush(); esp_restart(); }
  }
#endif
}

// grownups::Hooks::sleep: a BOOT release before 3 s (D5). Runs inside grownups::poll, called from
// housekeeping() between lv_timer_handler() passes, so no flush is in progress when it never returns.
void onBootSleep() {
  if (busy()) { Serial.println("[setup] BOOT: busy, no sleep"); return; }
  Serial.println("[setup] BOOT: deep sleep");
  deepSleep("boot");
}

// Called every loop pass, in the language loop too (D4): BOOT button, backlight dim, first-time
// deep sleep, settings-mode timeout.
void housekeeping() {
  grownups::poll(millis(), s_touchDown);
  if (grownups::buttonDown()) activity();
  const uint32_t now = millis();                  // after activity(): never older than s_lastActivity
  const setup_rules::SetupIdle idle = setup_rules::setupIdle(now, s_lastActivity, s_lastPhone, busy(), s_firstTime, s_sleepLimit);
  if (idle == setup_rules::SetupIdle::Sleep) {
    Serial.printf("[setup] idle %lu s: deep sleep\n", (unsigned long)(s_sleepLimit / 1000));
    deepSleep("idle");
  }
  if (idle == setup_rules::SetupIdle::Dim && !s_dimmed) {
    s_dimmed = true;
    if (s_hw.backlight) s_hw.backlight(28);
    Serial.println("[setup] idle 2 min: backlight dimmed");
  }
  if (!s_firstTime && !busy() && now - s_lastActivity >= s_idleLimit) {
    Serial.printf("[setup] settings mode idle %lu s: back to the pet, nothing changed\n", (unsigned long)(s_idleLimit / 1000));
    restartInto(Intent::None);
  }
}

// D1/4.2: Later = complete with the compiled defaults, the chosen language, and the Wi-Fi if one was joined
// (only a joined network is ever stored while setup is not complete).
void later() {
  setup_rules::SetupValues v = setup_rules::emptyValues();
  v.lang = language() == Lang::EN ? UI_LANG_EN : UI_LANG_NL;
  strlcpy(v.ssid, settings::values().ssid, sizeof(v.ssid));
  strlcpy(v.pass, settings::values().pass, sizeof(v.pass));
  settings::save(v);
  settings::setComplete(true);
  Serial.printf("[setup] later: completed with the defaults, %s\n", v.ssid[0] ? "Wi-Fi kept" : "no Wi-Fi");
  restartInto(Intent::None);
}

}  // namespace

Intent takeBootIntent() {
  const uint32_t v = s_intent;
  s_intent = 0;
  if (esp_reset_reason() != ESP_RST_SW) return Intent::None;   // power-on / EN / panic: never trusted
  if (v == INTENT_SETTINGS) return Intent::Settings;
  if (v == INTENT_FIRST) return Intent::FirstTime;
  return Intent::None;
}

void restartInto(Intent i) {
  s_intent = i == Intent::Settings ? INTENT_SETTINGS : i == Intent::FirstTime ? INTENT_FIRST : 0;
  Serial.printf("[setup] restart into %s\n", i == Intent::Settings ? "settings" : i == Intent::FirstTime ? "first-time setup" : "the pet");
  Serial.flush();
  esp_restart();
}

void run(const Hooks& hw, bool firstTime) {
  s_hw = hw;
  s_nets = new Net[MAX_NETS];
  s_firstTime = firstTime;
  Serial.printf("[setup] mode: %s\n", firstTime ? "first-time setup" : "settings");
  logWake();
  setLanguage(settings::language() == UI_LANG_EN ? Lang::EN : Lang::NL);
  logHeap("boot");

  // Wi-Fi before LVGL (as in the normal boot). Without a stored network step one comes first, and it needs the
  // scan: in STA mode, before the AP (D4), asynchronously so the first screen shows at once.
  const setup_rules::SetupValues& stored = settings::values();
  strlcpy(s_ssid, stored.ssid, sizeof(s_ssid));
  strlcpy(s_pass, stored.pass, sizeof(s_pass));
  setZone();
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  makeIdentity();                         // after the radio is on: esp_random() is then truly random
  if (!s_ssid[0]) WiFi.scanNetworks(true);
  logHeap("wifi sta");

  s_hw.displayBegin();
  s_hw.touchBegin();
  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchRead);
  lv_timer_set_period(lv_indev_get_read_timer(indev), 10);

  grownups::begin({nullptr, settings::factoryReset, onBootSleep});   // BOOT: hint + erase screen + short press = deep sleep; settings release = nothing here
  activity();
  s_lastPhone = s_lastActivity;           // no phone yet: never defers the sleep
  if (s_firstTime) {
    buildLanguageScreen();
    logHeap("screen");
    while (!s_nextTapped) { serialKeys(); housekeeping(); pump(5); }
    Serial.printf("[setup] language chosen: %s\n", language() == Lang::EN ? "EN" : "NL");
  } else {
    logHeap("screen");
  }
  enter(setup_rules::setupStart(s_ssid[0] != 0));

  for (;;) {
    if (s_dns) s_dns->processNextRequest();
    if (s_server) s_server->handleClient();
    pollStations();
    if (s_rescanAt && (int32_t)(millis() - s_rescanAt) >= 0) { s_rescanAt = 0; if (ownNetwork()) rescan(); }
    if (s_saveAt && (int32_t)(millis() - s_saveAt) >= 0) { s_saveAt = 0; finishSave(); }
    if (s_eventAt && (int32_t)(millis() - s_eventAt) >= 0) {
      s_eventAt = 0;
      const SetupPhase to = setup_rules::setupNext(s_phase, s_event);
      if (to != s_phase) enter(to);
    }
    serialKeys();
    housekeeping();
    lv_timer_handler();
    lightAfterFirstFrame();
    dumpNewScreen();
    delay(5);
  }
}

}  // namespace setupmode
