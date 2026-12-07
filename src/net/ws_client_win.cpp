// Server link for Windows: WinHTTP (Windows 8+), which brings its own TLS. wss://
// URLs use the HTTP/2 streaming transport (h2_link_win.cpp) when available,
// everything else a WebSocket.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>
#include <thread>
#include "h2_link_win.h"
#include "ws_client.h"

namespace {
struct Handle {
  HINTERNET h = nullptr;
  ~Handle() { if (h) WinHttpCloseHandle(h); }
};

HINTERNET connectWs(const WsUrl& u, Handle& session, Handle& conn) {
  session.h = WinHttpOpen(L"Ironvow", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
  if (!session.h) return nullptr;
  WinHttpSetTimeouts(session.h, 5000, 5000, 8000, 8000);
  std::wstring host(u.host.begin(), u.host.end());
  conn.h = WinHttpConnect(session.h, host.c_str(), u.port, 0);
  if (!conn.h) return nullptr;
  Handle req;
  req.h = WinHttpOpenRequest(conn.h, L"GET", L"/", nullptr, nullptr, nullptr, u.secure ? WINHTTP_FLAG_SECURE : 0);
  if (!req.h || !WinHttpSetOption(req.h, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0) ||
      !WinHttpSendRequest(req.h, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(req.h, nullptr)) return nullptr;
  HINTERNET ws = WinHttpWebSocketCompleteUpgrade(req.h, 0);
  // The default receive timeout would drop players waiting quietly in a room.
  DWORD never = 0;
  if (ws) WinHttpSetOption(ws, WINHTTP_OPTION_RECEIVE_TIMEOUT, &never, sizeof never);
  return ws;
}

void sender(WsLink& l, HINTERNET ws) {
  std::unique_lock<std::mutex> lk(l.mtx);
  for (;;) {
    l.cv.wait(lk, [&] { return l.stop || !l.out.empty() || l.state == WsLink::Closed; });
    while (!l.out.empty() && l.state != WsLink::Closed) {
      WsLink::Bytes m = std::move(l.out.front());
      l.out.pop_front();
      lk.unlock();
      DWORD e = WinHttpWebSocketSend(ws, WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE, m.data(), (DWORD)m.size());
      lk.lock();
      if (e != NO_ERROR) { l.stop = true; break; }
    }
    if (l.stop || l.state == WsLink::Closed) break;
  }
  lk.unlock();
  WinHttpCloseHandle(ws);  // also aborts the blocked receive
}
}  // namespace

WsLink::~WsLink() = default;

namespace WsImpl {
bool prepare(WsLink&) { return true; }
void wake(WsLink& l) { l.cv.notify_all(); }
void run(std::shared_ptr<WsLink> l, WsUrl url) {
  if (url.secure && H2LinkWin::run(*l, url) == H2LinkWin::DONE) {
    { std::lock_guard<std::mutex> lk(l->mtx); l->state = WsLink::Closed; }
    l->cv.notify_all();
    return;
  }
  Handle session, conn;
  HINTERNET ws = connectWs(url, session, conn);
  if (!ws) { l->state = WsLink::Closed; return; }
  l->state = WsLink::Open;
  std::thread tx([&] { sender(*l, ws); });
  WsLink::Bytes msg;
  uint8_t buf[4096];
  for (;;) {
    DWORD n = 0;
    WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
    if (WinHttpWebSocketReceive(ws, buf, sizeof buf, &n, &type) != NO_ERROR || type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) break;
    msg.insert(msg.end(), buf, buf + n);
    if (type != WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE) continue;  // more fragments follow
    std::lock_guard<std::mutex> lk(l->mtx);
    l->in.push_back(std::move(msg));
    msg.clear();
  }
  { std::lock_guard<std::mutex> lk(l->mtx); l->state = WsLink::Closed; }
  l->cv.notify_all();
  tx.join();
}
}  // namespace WsImpl
#endif
