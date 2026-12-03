// WebSocket client on a background thread. Linux uses OpenSSL, Windows its
// built-in WinHTTP, so ws:// and wss:// work without bundling a TLS library.
#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct WsUrl {
  bool secure = true;
  std::string host;
  uint16_t port = 443;
  static bool parse(const std::string& text, WsUrl& out);
};

// State shared with the worker, which may outlive the WsClient while a blocking
// connect finishes.
struct WsLink {
  enum State { Connecting, Open, Closed };
  using Bytes = std::vector<uint8_t>;
  std::atomic<int> state{Connecting};
  std::atomic<bool> stop{false};
  std::mutex mtx;
  std::condition_variable cv;
  std::deque<Bytes> in, out;
  int wakeFd = -1;  // Linux: interrupts poll() when there is something to send
  ~WsLink();
};

class WsClient {
 public:
  using Bytes = WsLink::Bytes;
  WsClient() = default;
  WsClient(const WsClient&) = delete;
  WsClient& operator=(const WsClient&) = delete;
  ~WsClient() { close(); }

  bool open(const std::string& url);
  void close();  // flushes queued messages in the background
  int state() const { return link_ ? link_->state.load() : (int)WsLink::Closed; }
  // Realtime messages are dropped rather than queued behind a slow connection.
  void send(Bytes msg, bool realtime = false);
  bool recv(Bytes& msg);

 private:
  std::shared_ptr<WsLink> link_;
};

namespace WsImpl {  // per platform
bool prepare(WsLink& l);
void wake(WsLink& l);
void run(std::shared_ptr<WsLink> l, WsUrl url);
}  // namespace WsImpl
