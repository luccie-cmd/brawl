// Minimal non-blocking IPv4 UDP sockets over the OS API (BSD sockets / Winsock).
#pragma once
#include <cstdint>
#include <string>

struct Addr {
  uint32_t ip = 0;    // network byte order
  uint16_t port = 0;  // host byte order
  bool operator==(const Addr& o) const { return ip == o.ip && port == o.port; }
  bool valid() const { return ip != 0 && port != 0; }
  std::string str() const;
};

namespace Net {
constexpr uint16_t DEFAULT_PORT = 47820;
bool init();       // WSAStartup on Windows; no-op elsewhere
void shutdown();
// Parses "host", "host:port", "1.2.3.4" or "1.2.3.4:port" (DNS names allowed).
bool resolve(const std::string& text, uint16_t defPort, Addr& out);
std::string localIp();  // best-guess LAN address of this machine
}  // namespace Net

class UdpSocket {
 public:
  UdpSocket() = default;
  UdpSocket(const UdpSocket&) = delete;
  UdpSocket& operator=(const UdpSocket&) = delete;
  ~UdpSocket() { close(); }

  bool open(uint16_t port);  // 0 = any free port
  void close();
  bool isOpen() const { return fd_ != -1; }
  bool send(const Addr& to, const void* data, int len);
  int recv(Addr& from, void* buf, int cap);  // bytes, or -1 if nothing pending
  uint16_t localPort() const;

 private:
  intptr_t fd_ = -1;
};
