// Android has no OpenSSL-style CA bundle: load the system's trusted root
// certificates (one PEM file per certificate) into an OpenSSL context.
#pragma once
#ifdef __ANDROID__
#include <openssl/ssl.h>

namespace AndroidCa {
bool load(SSL_CTX* ctx);  // false if no certificate could be loaded
}
#endif
