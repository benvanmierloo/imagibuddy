#include "update_check.h"
#include <Arduino.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <atomic>
#include <esp_heap_caps.h>
#include <lwip/dns.h>
#include <lwip/tcpip.h>
#include <string.h>
#include <strings.h>

using version::Version;

namespace {

// --- the time limits (D6): one per step, and the read also ends at TOTAL_MS, so the whole stays under 20 s ---
const uint32_t DNS_MS = 4000, CONNECT_MS = 5000, TLS_MS = 8000, READ_MS = 5000, TOTAL_MS = 18000;
static_assert(DNS_MS + CONNECT_MS + TLS_MS < TOTAL_MS, "a slow start must leave time to read");
// --- the heap guard (D7), measured on the board: the request took at most 58.2 KB (118.3 KB free before,
// 60.1 KB at its lowest), so 80 KB leaves Wi-Fi about 20 KB. A TLS record buffer is one 16.7 KB block. ---
const uint32_t MIN_FREE = 80000, MIN_BLOCK = 20000;

const int BODY_MAX = 32;       // a version and a line end; anything longer is not one
const int HEAD_MAX = 4096;     // GitHub Pages sends about 700 B of headers

// --- the remembered version ---
Version s_latest = {0, 0, 0};  // 0.0.0 = none
bool    s_loaded = false;

uint64_t pack(const Version& v) { return ((uint64_t)v.major << 32) | ((uint64_t)v.minor << 16) | v.patch; }

void load() {
  if (s_loaded) return;
  s_loaded = true;
  Preferences p;
  if (!p.begin("update", true)) return;   // fails cleanly while the namespace is new
  const uint64_t u = p.getULong64("latest", 0);
  p.end();
  s_latest = {(uint16_t)(u >> 32), (uint16_t)(u >> 16), (uint16_t)u};
}

void remember(const Version& v) {
  load();
  if (pack(v) == pack(s_latest)) return;
  s_latest = v;
  Preferences p;
  const bool ok = p.begin("update", false) && p.putULong64("latest", pack(v));
  p.end();
  Serial.printf("[update] remembered %u.%u.%u%s\n", v.major, v.minor, v.patch, ok ? "" : " (NVS write FAILED)");
}

// --- the address ---
struct Url { char host[64]; uint16_t port; const char* path; };

bool splitUrl(const char* u, Url& out) {
  if (strncmp(u, "https://", 8) != 0) return false;
  u += 8;
  const size_t n = strcspn(u, ":/");
  if (!n || n >= sizeof(out.host)) return false;
  memcpy(out.host, u, n);
  out.host[n] = 0;
  u += n;
  out.port = *u == ':' ? (uint16_t)atoi(u + 1) : 443;
  out.path = strchr(u, '/');
  return out.port && out.path;
}

// --- DNS with a limit: the client's own lookup blocks for as long as lwIP keeps retrying ---
// Static, because the answer may come after we stopped waiting. One request per boot, so nothing is overwritten.
enum : uint8_t { DNS_WAIT, DNS_OK, DNS_FAILED };
std::atomic<uint8_t> s_dns{DNS_WAIT};
uint32_t s_dnsAddr = 0;

void onDns(const char*, const ip_addr_t* a, void*) {   // on the TCP/IP task
  if (a) s_dnsAddr = ip_2_ip4(a)->addr;
  s_dns = a ? DNS_OK : DNS_FAILED;
}

bool resolve(const char* host, uint32_t limitMs, IPAddress& ip) {
  s_dns = DNS_WAIT;
  ip_addr_t a;
  LOCK_TCPIP_CORE();
  const err_t e = dns_gethostbyname_addrtype(host, &a, onDns, nullptr, LWIP_DNS_ADDRTYPE_IPV4);
  UNLOCK_TCPIP_CORE();
  if (e == ERR_OK) { ip = IPAddress(ip_2_ip4(&a)->addr); return true; }   // cached, or an IP address already
  if (e != ERR_INPROGRESS) return false;
  for (const uint32_t t0 = millis(); s_dns == DNS_WAIT && millis() - t0 < limitMs;) delay(10);
  if (s_dns != DNS_OK) return false;
  ip = IPAddress(s_dnsAddr);
  return true;
}

// --- the answer, byte by byte: status 200, then a body of at most BODY_MAX bytes ---
struct Reply {
  enum State : uint8_t { Head, Body, Done, Refused } state = Head;
  int  status = 0;
  char line[48];           // enough for the two lines that matter; a longer one is cut
  int  lineLen = 0, headLen = 0;
  int  length = -1;        // Content-Length, -1 = not given: the body ends when the server closes
  char body[BODY_MAX];
  int  bodyLen = 0;

  void feed(char c) {
    if (state == Head) {
      if (++headLen > HEAD_MAX) { state = Refused; return; }
      if (c != '\n') { if (c != '\r' && lineLen < (int)sizeof(line) - 1) line[lineLen++] = c; return; }
      line[lineLen] = 0;
      if (!status) {       // "HTTP/1.1 200 OK"
        const char* sp = strncmp(line, "HTTP/", 5) == 0 ? strchr(line, ' ') : nullptr;
        status = sp ? atoi(sp + 1) : -1;
        if (status != 200) state = Refused;
      } else if (!lineLen) {
        state = length == 0 ? Refused : Body;
      } else if (strncasecmp(line, "Content-Length:", 15) == 0) {
        length = atoi(line + 15);
        if (length < 0 || length > BODY_MAX) state = Refused;
      }
      lineLen = 0;
    } else if (state == Body) {
      if (bodyLen == BODY_MAX) { state = Refused; return; }
      body[bodyLen++] = c;
      if (bodyLen == length) state = Done;
    }
  }
  void closed() { state = state == Body && length < 0 ? Done : Refused; }
};

// The whole request. Returns what happened, for the log; `v` is set only for "ok". Everything is local.
const char* request(Version& v) {
  const uint32_t t0 = millis();
  Url url;
  if (!splitUrl(UPDATE_URL, url)) return "bad address";
  IPAddress ip;
  if (!resolve(url.host, DNS_MS, ip)) return "no DNS answer";

  NetworkClientSecure client;
  // No certificate check, on purpose (D4): the answer can only make a "newer version" line appear, and a pinned
  // root would silently end the check when it expires, on a device nobody updates.
  client.setInsecure();
  client.setConnectionTimeout(CONNECT_MS);        // milliseconds
  client.setHandshakeTimeout(TLS_MS / 1000);      // seconds
  if (!client.connect(ip, url.port, url.host, nullptr, nullptr, nullptr)) return "no connection";

  // The same bytes from every device: no version, no identifier. HTTP/1.0 = no chunked answer.
  char req[256];
  const int n = snprintf(req, sizeof(req), "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: esp32\r\nConnection: close\r\n\r\n",
                         url.path, url.host);
  if (n >= (int)sizeof(req) || client.write((const uint8_t*)req, n) != (size_t)n) return "request not sent";

  Reply r;
  const uint32_t t1 = millis();
  while (r.state < Reply::Done && millis() - t1 < READ_MS && millis() - t0 < TOTAL_MS) {
    uint8_t buf[64];
    const int got = client.read(buf, sizeof(buf));                  // never blocks
    for (int i = 0; i < got; i++) r.feed((char)buf[i]);             // (bytes after the end change nothing)
    if (got > 0) continue;
    if (!client.connected()) r.closed();
    else delay(10);
  }
  if (r.state < Reply::Done) return "no answer in time";
  if (r.status != 200) return "not a 200 answer";
  if (r.state != Reply::Done || !version::parse(r.body, r.bodyLen, v)) return "not a version";
  return "ok";
}

void logState(const char* tag) {
  Serial.printf("[update] %s: free=%u largest8bit=%u minfree=%u stack left=%u\n", tag, (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), (unsigned)ESP.getMinFreeHeap(),
                (unsigned)uxTaskGetStackHighWaterMark(nullptr));
}

}  // namespace

void update_check::fetch() {
  logState("before");
  if (ESP.getFreeHeap() < MIN_FREE || heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < MIN_BLOCK) {
    Serial.println("[update] check skipped: not enough heap");
    return;
  }
  const uint32_t t0 = millis();
  Version v = {0, 0, 0};
  const char* what = request(v);
  Serial.printf("[update] check: %s (%lu ms)\n", what, (unsigned long)(millis() - t0));
  logState("after");                 // minfree = the lowest during the request; the client is gone here
  if (strcmp(what, "ok") != 0) return;   // what was known before stays
  Serial.printf("[update] published %u.%u.%u, installed %s%s\n", v.major, v.minor, v.patch, FW_VERSION,
                version::newer(v, version::installed()) ? ": newer" : "");
  remember(v);
}

bool update_check::available(Version& v) {
#ifdef UPDATE_FAKE_LATEST   // developer only: -DUPDATE_FAKE_LATEST=\"9.9.9\" = that version is known, without network
  Version f;
  if (version::parse(UPDATE_FAKE_LATEST, strlen(UPDATE_FAKE_LATEST), f)) { s_latest = f; s_loaded = true; }
#endif
  load();
  if (!version::newer(s_latest, version::installed())) return false;
  v = s_latest;
  return true;
}
