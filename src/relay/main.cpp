// ironvow-relay: standalone, headless relay server (no graphics libraries), for
// running on a VPS or any always-on machine.  Usage: ironvow-relay [port]
#include <cstdlib>
#include "../net/relay.h"

int main(int argc, char** argv) {
  int port = argc > 1 ? std::atoi(argv[1]) : Relay::DEFAULT_PORT;
  if (port <= 0 || port > 65535) port = Relay::DEFAULT_PORT;
  return Relay::runServer((uint16_t)port);
}
