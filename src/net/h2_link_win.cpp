// The streaming transport (stream_proto.h) for Windows: WinHTTP speaks HTTP/2 itself
// (Windows 10 1607+), so this only drives requests: the event stream is read on the
// link's thread and a sender thread POSTs queued messages one batch at a time.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#include <string>
#include <thread>
#include "h2_link_win.h"
#include "stream_proto.h"

#ifndef WINHTTP_OPTION_ENABLE_HTTP_PROTOCOL
#define WINHTTP_OPTION_ENABLE_HTTP_PROTOCOL 133
#endif
#ifndef WINHTTP_OPTION_HTTP_PROTOCOL_USED
#define WINHTTP_OPTION_HTTP_PROTOCOL_USED 134
#endif
#ifndef WINHTTP_PROTOCOL_FLAG_HTTP2
#define WINHTTP_PROTOCOL_FLAG_HTTP2 0x1
#endif

namespace {
constexpr size_t MAX_BATCH = 16000;

struct Handle {
  HINTERNET h = nullptr;
  ~Handle() { if (h) WinHttpCloseHandle(h); }
};

std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

HINTERNET openRequest(HINTERNET conn, const wchar_t* verb, const std::string& path, bool secure) {
  HINTERNET r = WinHttpOpenRequest(conn, verb, wide(path).c_str(), nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
  DWORD h2 = WINHTTP_PROTOCOL_FLAG_HTTP2;
  if (r) WinHttpSetOption(r, WINHTTP_OPTION_ENABLE_HTTP_PROTOCOL, &h2, sizeof h2);
  return r;
}

DWORD statusOf(HINTERNET r) {
  DWORD code = 0, size = sizeof code;
  WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &size,
                      WINHTTP_NO_HEADER_INDEX);
  return code;
}

bool usedHttp2(HINTERNET r) {
  DWORD used = 0, size = sizeof used;
  return WinHttpQueryOption(r, WINHTTP_OPTION_HTTP_PROTOCOL_USED, &used, &size) && (used & WINHTTP_PROTOCOL_FLAG_HTTP2);
}

bool postBatch(HINTERNET conn, bool secure, const std::string& path, const std::string& body) {
  Handle r;
  r.h = openRequest(conn, L"POST", path, secure);
  const wchar_t* type = L"Content-Type: application/octet-stream\r\n";
  return r.h && WinHttpSendRequest(r.h, type, (DWORD)-1L, (LPVOID)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0) &&
         WinHttpReceiveResponse(r.h, nullptr) && statusOf(r.h) / 100 == 2;
}

// Posts queued messages in order until the link stops or fails, then aborts the stream.
void sender(WsLink& l, HINTERNET conn, HINTERNET events, bool secure, std::string token) {
  uint32_t seq = 0;
  std::unique_lock<std::mutex> lk(l.mtx);
  for (;;) {
    l.cv.wait(lk, [&] { return l.stop || !l.out.empty() || l.state == WsLink::Closed; });
    if (l.state == WsLink::Closed || l.out.empty()) break;  // closed, or stopping with nothing left
    std::string body;
    while (!l.out.empty() && (body.empty() || body.size() + 2 + l.out.front().size() <= MAX_BATCH)) {
      StreamProto::pack(body, l.out.front().data(), l.out.front().size());
      l.out.pop_front();
    }
    lk.unlock();
    std::string path = std::string(StreamProto::POST_PATH) + "?t=" + token + "&n=" + std::to_string(seq++);
    bool ok = body.size() <= StreamProto::MAX_BODY && postBatch(conn, secure, path, body);
    lk.lock();
    if (!ok) break;
  }
  lk.unlock();
  WinHttpCloseHandle(events);  // also aborts the blocked read of the event stream
}
}  // namespace

namespace H2LinkWin {
Result run(WsLink& l, const WsUrl& u) {
  Handle session, conn;
  session.h = WinHttpOpen(L"Ironvow", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h) return NOT_H2;
  WinHttpSetTimeouts(session.h, 5000, 5000, 8000, 8000);
  conn.h = WinHttpConnect(session.h, wide(u.host).c_str(), u.port, 0);
  HINTERNET events = conn.h ? openRequest(conn.h, L"GET", StreamProto::STREAM_PATH, u.secure) : nullptr;
  if (!events) return NOT_H2;
  if (!WinHttpSendRequest(events, L"Accept: text/event-stream\r\n", (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
      !WinHttpReceiveResponse(events, nullptr) || !usedHttp2(events)) {
    WinHttpCloseHandle(events);
    return NOT_H2;  // no HTTP/2 (old Windows, or the server lacks it): try a WebSocket
  }
  if (statusOf(events) != 200) { WinHttpCloseHandle(events); return DONE; }
  DWORD never = 0;  // the server sends keep-alives; waiting quietly in a room is fine
  WinHttpSetOption(events, WINHTTP_OPTION_RECEIVE_TIMEOUT, &never, sizeof never);

  StreamProto::Parser parser;
  std::thread tx;
  char buf[8192];
  for (;;) {
    DWORD n = 0;
    if (!WinHttpReadData(events, buf, sizeof buf, &n) || n == 0) break;
    std::deque<StreamProto::Bytes> msgs;
    parser.feed(buf, n, msgs);
    if (parser.bad) break;
    if (!msgs.empty()) {
      std::lock_guard<std::mutex> lk(l.mtx);
      for (auto& m : msgs) l.in.push_back(std::move(m));
    }
    if (!tx.joinable() && !parser.token.empty()) {
      l.state = WsLink::Open;
      tx = std::thread(sender, std::ref(l), conn.h, events, u.secure, parser.token);
    }
  }
  { std::lock_guard<std::mutex> lk(l.mtx); l.state = WsLink::Closed; }
  l.cv.notify_all();
  if (tx.joinable()) tx.join();  // the sender closes the event request
  else WinHttpCloseHandle(events);
  return DONE;
}
}  // namespace H2LinkWin
#endif
