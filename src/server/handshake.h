// HTTP side of the server: WebSocket upgrade and a small status page.
#pragma once
#include <string>

namespace Http {
std::string header(const std::string& request, const std::string& name);  // "" if missing
std::string acceptKey(const std::string& clientKey);
std::string upgradeReply(const std::string& clientKey);
std::string page(const std::string& body);
}  // namespace Http
