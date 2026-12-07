// The streaming transport (stream_proto.h) over HTTP/2, for Linux / Android: one
// TLS connection, the event stream on stream 1 and a POST per batch of outgoing
// messages. Only what that needs is implemented: no server push, no priorities,
// and response headers are skipped (the session token in the stream proves success).
#pragma once
#ifndef _WIN32
#include "tls_stream.h"
#include "ws_client.h"

namespace H2Link {
void run(WsLink& l, TlsStream& s, const WsUrl& u);  // returns when the link is over
}
#endif
