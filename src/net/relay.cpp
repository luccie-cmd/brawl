#include "relay.h"
#include <chrono>
#include <cstdio>
#include <thread>
#include "packet.h"
#include "stun.h"

namespace {
double nowSec() {
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}

struct Room {
  uint64_t id = 0;
  Addr who[2];
  double seen[2] = {0, 0};
  bool used(int i) const { return who[i].valid(); }
  int count() const { return used(0) + used(1); }
};

void log(const char* fmt, const std::string& a = "", unsigned long long b = 0) {
  std::printf(fmt, a.c_str(), b);
  std::printf("\n");
  std::fflush(stdout);
}
}  // namespace

namespace Relay {
std::vector<uint8_t> joinPacket(uint64_t room) {
  Writer w;
  w.put<uint32_t>(MAGIC); w.put<uint8_t>(JOIN); w.put<uint64_t>(room);
  return w.b;
}

bool parseJoined(const uint8_t* d, int n, uint64_t room, bool& paired) {
  Reader r(d, (size_t)n);
  if (r.get<uint32_t>() != MAGIC || !r.ok) return false;
  uint8_t type = r.get<uint8_t>();
  uint64_t id = r.get<uint64_t>();
  uint8_t count = r.get<uint8_t>();
  if (!r.ok || type != JOINED || id != room) return true;
  paired = count >= 2;
  return true;
}

int runServer(uint16_t port) {
  if (!Net::init()) { std::fprintf(stderr, "relay: network init failed\n"); return 1; }
  UdpSocket sock;
  if (!sock.open(port)) {
    std::fprintf(stderr, "relay: cannot open UDP port %u (already in use?)\n", port);
    return 1;
  }
  std::printf("Ironvow relay running on UDP port %u   (Ctrl+C to stop)\n", port);
  std::printf("  LAN address : %s:%u\n", Net::localIp().c_str(), port);
  std::fflush(stdout);

  // Learn our public address with STUN so we can tell the operator what to share.
  std::vector<Addr> stun;
  for (const char* s : Stun::servers()) { Addr a; if (Net::resolve(s, 3478, a)) stun.push_back(a); }
  uint8_t tx[12];
  Stun::newTxid(tx);
  std::vector<uint8_t> req = Stun::request(tx);
  double started = nowSec(), lastStun = 0;
  bool stunDone = stun.empty();
  if (stun.empty()) log("  public addr : unknown (no internet / DNS?)");

  std::vector<Room> rooms;
  uint8_t buf[2048];
  double lastPrune = nowSec();
  unsigned long long forwarded = 0, lastReported = 0;
  for (;;) {
    double t = nowSec();
    if (!stunDone) {
      if (t - lastStun > 0.5) { sock.send(stun[(size_t)(t * 2) % stun.size()], req.data(), (int)req.size()); lastStun = t; }
      if (t - started > 4) { stunDone = true; log("  public addr : unknown (STUN servers did not answer)"); }
    }
    Addr from;
    int n = sock.recv(from, buf, sizeof buf);
    if (n < 0) {
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    } else if (Stun::isStun(buf, n)) {
      Addr pub;
      if (!stunDone && Stun::parse(buf, n, tx, pub)) {
        stunDone = true;
        std::printf("  public addr : %s\n", pub.str().c_str());
        std::printf("\nPlayers enter  %s  under Online > Relay server.\n", pub.str().c_str());
        std::printf("If this machine is behind a router, forward UDP port %u to it, and allow it in the firewall.\n\n", port);
        std::fflush(stdout);
      }
    } else {
      Reader r(buf, (size_t)n);
      if (n >= 13 && r.get<uint32_t>() == MAGIC && r.ok) {  // control: join a room
        r.get<uint8_t>();
        uint64_t id = r.get<uint64_t>();
        Room* room = nullptr;
        for (Room& rm : rooms) if (rm.id == id) room = &rm;
        if (!room) { rooms.push_back(Room()); room = &rooms.back(); room->id = id; }
        int slot = room->who[0] == from ? 0 : room->who[1] == from ? 1 : !room->used(0) ? 0 : !room->used(1) ? 1 : -1;
        if (slot >= 0) {
          if (!(room->who[slot] == from)) {
            room->who[slot] = from;
            log(room->count() == 2 ? "  %s joined room %016llx - PAIRED, relaying" : "  %s joined room %016llx - waiting for partner",
                from.str(), (unsigned long long)id);
          }
          room->seen[slot] = t;
        }
        Writer w;
        w.put<uint32_t>(MAGIC); w.put<uint8_t>(JOINED); w.put<uint64_t>(id); w.put<uint8_t>((uint8_t)room->count());
        sock.send(from, w.b.data(), (int)w.b.size());
      } else {  // data: forward verbatim to the partner in the same room
        for (Room& rm : rooms) {
          int me = rm.who[0] == from ? 0 : rm.who[1] == from ? 1 : -1;
          if (me < 0) continue;
          rm.seen[me] = t;
          if (rm.used(1 - me)) { sock.send(rm.who[1 - me], buf, n); forwarded++; }
          break;
        }
      }
    }
    if (t - lastPrune > 5) {  // forget players idle for 30 s, report traffic
      lastPrune = t;
      for (Room& rm : rooms)
        for (int i = 0; i < 2; i++)
          if (rm.used(i) && t - rm.seen[i] > 30) { log("  %s left room %016llx (timeout)", rm.who[i].str(), rm.id); rm.who[i] = Addr(); }
      std::vector<Room> keep;
      for (Room& rm : rooms) if (rm.count()) keep.push_back(rm);
      rooms.swap(keep);
      if (forwarded != lastReported) {
        std::printf("  relayed %llu packets, %zu active room(s)\n", forwarded, rooms.size());
        std::fflush(stdout);
        lastReported = forwarded;
      }
    }
  }
}
}  // namespace Relay
