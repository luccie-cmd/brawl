#include "socket.h"
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
using socklen_t = int;
#define CLOSESOCK closesocket
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define CLOSESOCK ::close
#endif

std::string Addr::str() const {
  in_addr a;
  a.s_addr = ip;
  char buf[64];
  std::strncpy(buf, inet_ntoa(a), sizeof buf - 1);
  buf[sizeof buf - 1] = 0;
  return std::string(buf) + ":" + std::to_string(port);
}

namespace Net {
bool init() {
#ifdef _WIN32
  WSADATA d;
  return WSAStartup(MAKEWORD(2, 2), &d) == 0;
#else
  return true;
#endif
}

void shutdown() {
#ifdef _WIN32
  WSACleanup();
#endif
}

bool resolve(const std::string& text, uint16_t defPort, Addr& out) {
  std::string host = text;
  uint16_t port = defPort;
  size_t colon = text.rfind(':');
  if (colon != std::string::npos) {
    host = text.substr(0, colon);
    int p = std::atoi(text.substr(colon + 1).c_str());
    if (p <= 0 || p > 65535) return false;
    port = (uint16_t)p;
  }
  while (!host.empty() && host.back() == ' ') host.pop_back();
  while (!host.empty() && host.front() == ' ') host.erase(host.begin());
  if (host.empty()) return false;
  addrinfo hints{}, *res = nullptr;
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_DGRAM;
  if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) return false;
  out.ip = ((sockaddr_in*)res->ai_addr)->sin_addr.s_addr;
  out.port = port;
  freeaddrinfo(res);
  return out.ip != 0;
}

std::string localIp() {
  // "Connect" a UDP socket to a public address (sends nothing) and read back the
  // interface address the OS would route through.
  intptr_t s = (intptr_t)socket(AF_INET, SOCK_DGRAM, 0);
  if (s < 0) return "?";
  sockaddr_in to{};
  to.sin_family = AF_INET;
  to.sin_port = htons(53);
  inet_pton(AF_INET, "8.8.8.8", &to.sin_addr);
  std::string result = "?";
  if (connect((decltype(socket(0, 0, 0)))s, (sockaddr*)&to, sizeof to) == 0) {
    sockaddr_in me{};
    socklen_t len = sizeof me;
    if (getsockname((decltype(socket(0, 0, 0)))s, (sockaddr*)&me, &len) == 0) {
      char buf[INET_ADDRSTRLEN];
      if (inet_ntop(AF_INET, &me.sin_addr, buf, sizeof buf)) result = buf;
    }
  }
  CLOSESOCK((decltype(socket(0, 0, 0)))s);
  return result;
}
}  // namespace Net

bool UdpSocket::open(uint16_t port) {
  close();
  auto s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
#ifdef _WIN32
  if (s == INVALID_SOCKET) return false;
  u_long nb = 1;
  ioctlsocket(s, FIONBIO, &nb);
#else
  if (s < 0) return false;
  fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  a.sin_port = htons(port);
  if (bind(s, (sockaddr*)&a, sizeof a) != 0) { CLOSESOCK(s); return false; }
  fd_ = (intptr_t)s;
  return true;
}

void UdpSocket::close() {
  if (fd_ != -1) CLOSESOCK((decltype(socket(0, 0, 0)))fd_);
  fd_ = -1;
}

bool UdpSocket::send(const Addr& to, const void* data, int len) {
  if (fd_ == -1) return false;
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = to.ip;
  a.sin_port = htons(to.port);
  return sendto((decltype(socket(0, 0, 0)))fd_, (const char*)data, len, 0, (sockaddr*)&a, sizeof a) == len;
}

int UdpSocket::recv(Addr& from, void* buf, int cap) {
  if (fd_ == -1) return -1;
  sockaddr_in a{};
  socklen_t len = sizeof a;
  int n = (int)recvfrom((decltype(socket(0, 0, 0)))fd_, (char*)buf, cap, 0, (sockaddr*)&a, &len);
  if (n < 0) return -1;
  from.ip = a.sin_addr.s_addr;
  from.port = ntohs(a.sin_port);
  return n;
}

uint16_t UdpSocket::localPort() const {
  if (fd_ == -1) return 0;
  sockaddr_in a{};
  socklen_t len = sizeof a;
  if (getsockname((decltype(socket(0, 0, 0)))fd_, (sockaddr*)&a, &len) != 0) return 0;
  return ntohs(a.sin_port);
}
