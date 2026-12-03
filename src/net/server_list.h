// Matchmaking servers the host can choose from: the built-in one plus any the
// player added. Invites name the server when a friend could not guess it.
#pragma once
#include <string>
#include <vector>
#include "ws_client.h"

class ServerList {
 public:
  void load(const std::string& file);
  void save() const;
  int count() const { return (int)urls_.size(); }
  const std::string& url() const { return urls_[sel_]; }
  void move(int d) { sel_ = (sel_ + d + count()) % count(); }
  bool add(const std::string& text);  // also selects it; false if it isn't an address
  bool removeSelected();              // the built-in server stays

  static std::string toUrl(const std::string& text);    // "" if invalid
  static std::string shortName(const std::string& url);  // toUrl() turns it back into `url`
  static std::string invite(const std::string& code, const std::string& url);
  static bool parseInvite(const std::string& text, std::string& code, std::string& url);

 private:
  std::string file_;
  std::vector<std::string> urls_;
  int sel_ = 0;
};

// Measures the round trip to a server by briefly opening rooms on it.
class ServerProbe {
 public:
  void start(const std::string& url);
  void stop() { ws_.close(); done_ = true; }
  void poll();
  std::string text() const;

 private:
  WsClient ws_;
  int ping_ = -1, tries_ = 0;
  double sent_ = 0;
  bool done_ = true, waiting_ = false;
};
