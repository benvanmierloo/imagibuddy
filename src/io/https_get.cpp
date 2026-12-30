#include "https_get.h"
#include <Arduino.h>
#include <NetworkClientSecure.h>
#include <atomic>
#include <esp_heap_caps.h>
#include <lwip/dns.h>
#include <lwip/tcpip.h>
#include <string.h>
#include <strings.h>

namespace {

// --- the time limits (update-notice D6): one per step, and the read also ends at the request's own limit ---
const uint32_t DNS_MS = 4000, CONNECT_MS = 5000, TLS_MS = 8000, READ_MS = 5000;
static_assert(DNS_MS + CONNECT_MS + TLS_MS < https_get::REQUEST_MS, "a slow start must leave time to read");
// --- the heap guard (update-notice D7), in memory that malloc can really use: ESP.getFreeHeap() also counts ~50 KB of
// instruction RAM. Measured on the board: a request usually takes up to 58 KB (once 63 KB, counted as a worst case),
// and 65 KB or more is usable before one, so 60 KB lets every normal boot through and stops one that would run out.
// A TLS record buffer is one 16.7 KB block. ---
const uint32_t MIN_USABLE = 60000, MIN_BLOCK = 20000;

const int HEAD_MAX = 4096;     // the servers send up to about 700 B of headers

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
// Static, because an answer may come after we stopped waiting. Each lookup has its own number, so a late answer to
// an earlier one is never taken for this one's.
enum : uint8_t { DNS_WAIT, DNS_OK, DNS_FAILED };
std::atomic<uint8_t>  s_dns{DNS_WAIT};
std::atomic<uint32_t> s_dnsSeq{0};
uint32_t s_dnsAddr = 0;

void onDns(const char*, const ip_addr_t* a, void* seq) {   // on the TCP/IP task
  if ((uint32_t)(uintptr_t)seq != s_dnsSeq) return;
  if (a) s_dnsAddr = ip_2_ip4(a)->addr;
  s_dns = a ? DNS_OK : DNS_FAILED;
}

bool resolve(const char* host, uint32_t limitMs, IPAddress& ip) {
  ip_addr_t a;
  LOCK_TCPIP_CORE();                                        // no callback can run in here
  s_dns = DNS_WAIT;
  const uint32_t seq = ++s_dnsSeq;
  const err_t e = dns_gethostbyname_addrtype(host, &a, onDns, (void*)(uintptr_t)seq, LWIP_DNS_ADDRTYPE_IPV4);
  UNLOCK_TCPIP_CORE();
  if (e == ERR_OK) { ip = IPAddress(ip_2_ip4(&a)->addr); return true; }   // cached, or an IP address already
  if (e != ERR_INPROGRESS) return false;
  for (const uint32_t t0 = millis(); s_dns == DNS_WAIT && millis() - t0 < limitMs;) delay(10);
  if (s_dns != DNS_OK) return false;
  ip = IPAddress(s_dnsAddr);
  return true;
}

// --- the answer, byte by byte: status 200, then a body of at most `max` bytes, handed on as it comes ---
struct Reply {
  int max;
  bool (*sink)(void*, char);
  void* ctx;
  enum State : uint8_t { Head, Body, Done, Refused } state = Head;
  int  status = 0;
  char line[48] = "";      // enough for the lines that matter; a longer one is cut
  int  lineLen = 0, headLen = 0;
  int  length = -1;        // Content-Length, -1 = not given: the body ends when the server closes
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
        if (length < 0 || length > max) state = Refused;
      } else if (strncasecmp(line, "Transfer-Encoding:", 18) == 0) {
        state = Refused;   // never in an answer to HTTP/1.0
      }
      lineLen = 0;
    } else if (state == Body) {
      if (bodyLen == max || !sink(ctx, c)) { state = Refused; return; }
      if (++bodyLen == length) state = Done;
    }
  }
  void closed() { state = state == Body && length < 0 && bodyLen ? Done : Refused; }
};

uint32_t least(uint32_t a, uint32_t b) { return a < b ? a : b; }

// The whole request. Returns what happened, for the log: "ok" or a reason. Everything is local.
const char* request(const char* address, const char* accept, uint32_t totalMs, Reply& r) {
  const uint32_t t0 = millis();
  Url url;
  if (!splitUrl(address, url)) return "bad address";
  IPAddress ip;
  if (!resolve(url.host, least(DNS_MS, totalMs), ip)) return "no DNS answer";

  // The two blocking steps get what is left, never more than their own limit.
  uint32_t left = totalMs - least(totalMs, millis() - t0);
  if (left < 2000) return "no time left";
  const uint32_t connectMs = least(CONNECT_MS, left / 2);
  NetworkClientSecure client;
  client.setInsecure();                                                        // see the header
  client.setConnectionTimeout(connectMs);                                      // milliseconds
  client.setHandshakeTimeout(least(TLS_MS, left - connectMs) / 1000);          // seconds
  if (!client.connect(ip, url.port, url.host, nullptr, nullptr, nullptr)) return "no connection";

  // The same bytes from every device: no version, no identifier. HTTP/1.0 = no chunked answer.
  char req[400];
  const int n = snprintf(req, sizeof(req), "GET %s HTTP/1.0\r\nHost: %s\r\n%s%s%sUser-Agent: esp32\r\nConnection: close\r\n\r\n",
                         url.path, url.host, accept ? "Accept: " : "", accept ? accept : "", accept ? "\r\n" : "");
  if (n >= (int)sizeof(req) || client.write((const uint8_t*)req, n) != (size_t)n) return "request not sent";

  const uint32_t t1 = millis();
  while (r.state < Reply::Done && millis() - t1 < READ_MS && millis() - t0 < totalMs) {
    uint8_t buf[64];
    const int got = client.read(buf, sizeof(buf));                  // never blocks
    for (int i = 0; i < got; i++) r.feed((char)buf[i]);             // (bytes after the end change nothing)
    if (got > 0) continue;
    if (!client.connected()) r.closed();
    else delay(10);
  }
  if (r.state < Reply::Done) return "no answer in time";
  if (r.status != 200) return "not a 200 answer";
  return r.state == Reply::Done ? "ok" : "refused";
}

void logState(const char* tag, const char* when) {
  Serial.printf("[%s] %s: free=%u largest8bit=%u minfree=%u usable=%u stack left=%u\n", tag, when, (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), (unsigned)ESP.getMinFreeHeap(),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT), (unsigned)uxTaskGetStackHighWaterMark(nullptr));
}

}  // namespace

bool https_get::get(const char* tag, const char* url, int bodyMax, uint32_t budgetMs, bool (*feed)(void*, char), void* ctx,
                    const char* accept) {
  logState(tag, "before");
  if (heap_caps_get_free_size(MALLOC_CAP_8BIT) < MIN_USABLE || heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < MIN_BLOCK) {
    Serial.printf("[%s] check skipped: not enough heap\n", tag);
    return false;
  }
  const uint32_t t0 = millis();
  Reply r = {bodyMax, feed, ctx};
  const char* what = request(url, accept, least(budgetMs, REQUEST_MS), r);
  Serial.printf("[%s] check: %s (%lu ms, %d B)\n", tag, what, (unsigned long)(millis() - t0), r.bodyLen);
  logState(tag, "after");            // minfree = the lowest during the request; the client is gone here
  return strcmp(what, "ok") == 0;
}
