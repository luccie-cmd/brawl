#ifndef _WIN32
#include "h2_link.h"
#include <poll.h>
#include <unistd.h>
#include <chrono>
#include <set>
#include "h2_frame.h"
#include "stream_proto.h"

namespace {
constexpr uint32_t EVENTS = 1;             // stream id of the event stream
constexpr uint32_t OUR_WINDOW = 1u << 24;  // receive window we grant (connection and stream)
constexpr size_t MAX_INFLIGHT = 4, MAX_BATCH = 16000;

double now() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

struct Conn {
  WsLink& l;
  const WsUrl& u;
  std::string out, in, authority;
  StreamProto::Parser events;
  int64_t sendWin = 65535;          // connection-level window the server grants us
  uint32_t streamWin = 65535;       // per-stream window (POST bodies stay below it)
  uint32_t nextId = 3, seq = 0;
  std::set<uint32_t> posts;         // POST streams still open
  uint64_t unackedConn = 0, unackedEvents = 0;
  bool dead = false;

  Conn(WsLink& link, const WsUrl& url) : l(link), u(url) {
    authority = u.port == 443 ? u.host : u.host + ":" + std::to_string(u.port);
  }

  void request(uint32_t id, const char* method, const std::string& path, size_t bodyLen) {
    std::string b;
    H2::field(b, ":method", method);
    H2::field(b, ":scheme", "https");
    H2::field(b, ":authority", authority);
    H2::field(b, ":path", path);
    H2::field(b, "user-agent", "Ironvow");
    if (bodyLen) {
      H2::field(b, "content-type", "application/octet-stream");
      H2::field(b, "content-length", std::to_string(bodyLen));
    } else {
      H2::field(b, "accept", "text/event-stream");
      H2::field(b, "cache-control", "no-cache");
    }
    H2::frame(out, H2::HEADERS, H2::END_HEADERS | (bodyLen ? 0 : H2::END_STREAM), id, b);
  }

  void handle(const H2::Frame& f) {
    switch (f.type) {
      case H2::DATA: {
        unackedConn += f.payload.size();
        if (f.stream == EVENTS) {
          unackedEvents += f.payload.size();
          std::string d = H2::data(f);
          std::deque<StreamProto::Bytes> msgs;
          events.feed(d.data(), d.size(), msgs);
          if (!msgs.empty()) {
            std::lock_guard<std::mutex> lk(l.mtx);
            for (auto& m : msgs) l.in.push_back(std::move(m));
          }
        }
        if (f.flags & H2::END_STREAM) ended(f.stream);
        break;
      }
      case H2::HEADERS: {
        int st = H2::status(f);
        if (st >= (f.stream == EVENTS ? 3 : 4)) dead = true;  // refused (e.g. 403 challenge, 404 session gone)
        if (f.flags & H2::END_STREAM) ended(f.stream);
        break;
      }
      case H2::RST_STREAM:
      case H2::GOAWAY: dead = true; break;  // a lost POST would stall the server's ordering
      case H2::SETTINGS:
        if (f.flags & H2::ACK) break;
        for (size_t i = 0; i + 6 <= f.payload.size(); i += 6) {
          uint16_t id = (uint16_t)((uint8_t)f.payload[i] << 8 | (uint8_t)f.payload[i + 1]);
          if (id == H2::INITIAL_WINDOW_SIZE) streamWin = H2::get32(f.payload, i + 2);
        }
        H2::frame(out, H2::SETTINGS, H2::ACK, 0, "");
        break;
      case H2::PING:
        if (!(f.flags & H2::ACK) && f.payload.size() == 8) H2::frame(out, H2::PING, H2::ACK, 0, f.payload);
        break;
      case H2::WINDOW_UPDATE:
        if (f.stream == 0 && f.payload.size() == 4) sendWin += H2::get32(f.payload, 0) & 0x7fffffff;
        break;
      default: break;  // CONTINUATION, PRIORITY, unknown: nothing to do
    }
  }

  void ended(uint32_t id) {
    if (id == EVENTS) dead = true;
    else posts.erase(id);
  }

  void grant() {
    if (unackedConn > OUR_WINDOW / 4) { H2::frame(out, H2::WINDOW_UPDATE, 0, 0, H2::u32((uint32_t)unackedConn)); unackedConn = 0; }
    if (unackedEvents > OUR_WINDOW / 4) {
      H2::frame(out, H2::WINDOW_UPDATE, 0, EVENTS, H2::u32((uint32_t)unackedEvents));
      unackedEvents = 0;
    }
  }

  // Sends queued messages as one POST; false when there is nothing to send or no window.
  bool post() {
    std::string body;
    {
      std::lock_guard<std::mutex> lk(l.mtx);
      size_t n = 0, size = 0;
      while (n < l.out.size() && (n == 0 || size + 2 + l.out[n].size() <= MAX_BATCH)) size += 2 + l.out[n++].size();
      if (n == 0) return false;
      if (size > StreamProto::MAX_BODY) { dead = true; return false; }
      if ((int64_t)size > sendWin || size > streamWin) return false;  // wait for WINDOW_UPDATE
      for (size_t i = 0; i < n; i++) { StreamProto::pack(body, l.out.front().data(), l.out.front().size()); l.out.pop_front(); }
    }
    uint32_t id = nextId;
    nextId += 2;
    request(id, "POST", std::string(StreamProto::POST_PATH) + "?t=" + events.token + "&n=" + std::to_string(seq++), body.size());
    for (size_t i = 0; i < body.size(); i += H2::MAX_FRAME) {
      bool last = i + H2::MAX_FRAME >= body.size();
      H2::frame(out, H2::DATA, last ? H2::END_STREAM : 0, id, body.substr(i, H2::MAX_FRAME));
    }
    sendWin -= (int64_t)body.size();
    posts.insert(id);
    return true;
  }

  bool flush(TlsStream& s) {
    while (!out.empty()) {
      int n = s.write(out.data(), (int)out.size());
      if (n < 0) return false;
      if (n == 0) break;
      out.erase(0, (size_t)n);
    }
    return true;
  }
};
}  // namespace

namespace H2Link {
void run(WsLink& l, TlsStream& s, const WsUrl& u) {
  Conn c(l, u);
  c.out = H2::PREFACE;
  H2::frame(c.out, H2::SETTINGS, 0, 0, H2::setting(H2::ENABLE_PUSH, 0) + H2::setting(H2::INITIAL_WINDOW_SIZE, OUR_WINDOW));
  H2::frame(c.out, H2::WINDOW_UPDATE, 0, 0, H2::u32(OUR_WINDOW - 65535));
  c.request(EVENTS, "GET", StreamProto::STREAM_PATH, 0);
  const double deadline = now() + NET_TIMEOUT_MS / 1000.0;
  double stopBy = 0;
  char buf[16384];
  while (!c.dead) {
    int n;
    while ((n = s.read(buf, sizeof buf)) > 0) c.in.append(buf, (size_t)n);
    if (n < 0) break;
    H2::Frame f;
    int r = 0;
    while (!c.dead && (r = H2::next(c.in, f)) == 1) c.handle(f);
    if (r < 0 || c.dead || c.events.bad) break;
    bool open = !c.events.token.empty();
    if (open) l.state = WsLink::Open;
    else if (now() > deadline) break;
    c.grant();
    while (open && c.posts.size() < MAX_INFLIGHT && c.post()) {}
    if (l.stop) {  // leave once queued messages are delivered (or after 2 s)
      if (stopBy == 0) stopBy = now() + 2;
      bool idle;
      { std::lock_guard<std::mutex> lk(l.mtx); idle = l.out.empty() && c.posts.empty(); }
      if (idle || !open || now() > stopBy) {
        H2::frame(c.out, H2::GOAWAY, 0, 0, H2::u32(0) + H2::u32(0));
        c.flush(s);
        break;
      }
    }
    if (!c.flush(s)) break;
    pollfd p[2] = {{s.fd, (short)(POLLIN | s.want | (c.out.empty() ? 0 : POLLOUT)), 0}, {l.wakeFd, POLLIN, 0}};
    s.want = 0;
    poll(p, 2, 250);
    uint64_t v;
    if (p[1].revents && ::read(l.wakeFd, &v, sizeof v) < 0) continue;
  }
}
}  // namespace H2Link
#endif
