#ifdef __ANDROID__
#include "ca_store.h"
#include <dirent.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <cstdio>
#include <string>

namespace AndroidCa {
bool load(SSL_CTX* ctx) {
  // Android 14+ ships updatable roots in the Conscrypt APEX; older versions in /system.
  static const char* DIRS[] = {"/apex/com.android.conscrypt/cacerts", "/system/etc/security/cacerts"};
  X509_STORE* store = SSL_CTX_get_cert_store(ctx);
  int added = 0;
  for (const char* dir : DIRS) {
    DIR* d = opendir(dir);
    if (!d) continue;
    while (dirent* e = readdir(d)) {
      if (e->d_name[0] == '.') continue;
      FILE* f = std::fopen((std::string(dir) + "/" + e->d_name).c_str(), "r");
      if (!f) continue;
      if (X509* cert = PEM_read_X509(f, nullptr, nullptr, nullptr)) {
        if (X509_STORE_add_cert(store, cert) == 1) added++;
        X509_free(cert);
      }
      std::fclose(f);
    }
    closedir(d);
    if (added > 0) break;  // the first directory that has roots is the active set
  }
  return added > 0;
}
}  // namespace AndroidCa
#endif
