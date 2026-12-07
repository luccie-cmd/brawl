// Windows side of the streaming transport (stream_proto.h), over WinHTTP's HTTP/2.
#pragma once
#ifdef _WIN32
#include "ws_client.h"

namespace H2LinkWin {
enum Result { NOT_H2, DONE };  // NOT_H2: HTTP/2 unavailable, nothing was delivered
Result run(WsLink& l, const WsUrl& u);
}
#endif
