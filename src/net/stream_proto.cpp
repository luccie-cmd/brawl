#include "stream_proto.h"

namespace {
const char* B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
int val(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}
}  // namespace

namespace StreamProto {
std::string base64(const uint8_t* d, size_t n) {
  std::string out;
  out.reserve((n + 2) / 3 * 4);
  for (size_t i = 0; i < n; i += 3) {
    uint32_t v = (uint32_t)d[i] << 16 | (i + 1 < n ? (uint32_t)d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    out += B64[v >> 18 & 63];
    out += B64[v >> 12 & 63];
    out += i + 1 < n ? B64[v >> 6 & 63] : '=';
    out += i + 2 < n ? B64[v & 63] : '=';
  }
  return out;
}

bool unbase64(const std::string& s, Bytes& out) {
  out.clear();
  if (s.size() % 4) return false;
  for (size_t i = 0; i < s.size(); i += 4) {
    int a = val(s[i]), b = val(s[i + 1]), c = s[i + 2] == '=' ? 0 : val(s[i + 2]), d = s[i + 3] == '=' ? 0 : val(s[i + 3]);
    if (a < 0 || b < 0 || c < 0 || d < 0) return false;
    uint32_t v = (uint32_t)a << 18 | (uint32_t)b << 12 | (uint32_t)c << 6 | (uint32_t)d;
    out.push_back((uint8_t)(v >> 16));
    if (s[i + 2] != '=') out.push_back((uint8_t)(v >> 8));
    if (s[i + 3] != '=') out.push_back((uint8_t)v);
  }
  return true;
}

std::string event(const uint8_t* d, size_t n) { return "data: " + base64(d, n) + "\n\n"; }

void pack(std::string& body, const uint8_t* d, size_t n) {
  body += (char)(n >> 8 & 255);
  body += (char)(n & 255);
  body.append((const char*)d, n);
}

bool unpack(const std::string& body, std::vector<Bytes>& out) {
  size_t i = 0;
  while (i < body.size()) {
    if (i + 2 > body.size()) return false;
    size_t n = (size_t)(uint8_t)body[i] << 8 | (uint8_t)body[i + 1];
    i += 2;
    if (i + n > body.size()) return false;
    out.emplace_back(body.begin() + i, body.begin() + i + n);
    i += n;
  }
  return true;
}

void Parser::feed(const char* d, size_t n, std::deque<Bytes>& out) {
  buf.append(d, n);
  size_t start = 0, nl;
  while ((nl = buf.find('\n', start)) != std::string::npos) {
    std::string line = buf.substr(start, nl - start);
    start = nl + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty() || line[0] == ':') continue;
    if (line.compare(0, 6, "data: ") != 0) { bad = true; continue; }
    std::string v = line.substr(6);
    if (!v.empty() && v[0] == '!') { token = v.substr(1); continue; }
    Bytes m;
    if (unbase64(v, m)) out.push_back(std::move(m));
    else bad = true;
  }
  buf.erase(0, start);
  if (buf.size() > (1u << 20)) bad = true;
}
}  // namespace StreamProto
