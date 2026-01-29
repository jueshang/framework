#include "session/SessionManager.h"

#include <iomanip>
#include <random>
#include <sstream>
#include <iostream>

namespace http::session {

SessionManager& SessionManager::instance() {
  static SessionManager inst;
  return inst;
}

std::string SessionManager::randomTokenHex(size_t bytes) {
  // 生成 bytes 字节随机数，然后转 hex 字符串
  std::random_device rd;
  std::mt19937_64 gen(rd());
  std::uniform_int_distribution<int> dist(0, 255);

  std::ostringstream out;
  out << std::hex << std::setfill('0');
  for (size_t i = 0; i < bytes; ++i) {
    int v = dist(gen);
    out << std::setw(2) << v;
  }
  return out.str();
}

std::string SessionManager::createToken(const std::string& username, int ttlSeconds) {
  cleanupExpired();

  std::string token = randomTokenHex(32); // 32 bytes -> 64 hex chars
  auto now = std::chrono::steady_clock::now();

  Entry e;
  e.username = username;
  e.expireAt = now + std::chrono::seconds(ttlSeconds);

  size_t sz = 0;
  {
    std::lock_guard<std::mutex> lk(mu_);
    tokens_[token] = std::move(e);
    sz = tokens_.size();
  }

  std::cerr << "[Session] createToken user=" << username
            << " token=" << token.substr(0, 12) << "..."
            << " size=" << sz
            << " this=" << (const void*)this
            << "\n";
  return token;
}

std::optional<std::string> SessionManager::validate(const std::string& token) {
  auto now = std::chrono::steady_clock::now();
  std::lock_guard<std::mutex> lk(mu_);

  auto it = tokens_.find(token);
  std::cerr << "[Session] validate token=" << token.substr(0, 12) << "..."
            << " hit=" << (it != tokens_.end())
            << " size=" << tokens_.size()
            << " this=" << (const void*)this
            << "\n";

  if (it == tokens_.end()) return std::nullopt;
  if (now > it->second.expireAt) {
    tokens_.erase(it);
    return std::nullopt;
  }
  return it->second.username;
}

void SessionManager::revoke(const std::string& token) {
  std::lock_guard<std::mutex> lk(mu_);
  tokens_.erase(token);
}

void SessionManager::cleanupExpired() {
  auto now = std::chrono::steady_clock::now();
  std::lock_guard<std::mutex> lk(mu_);
  for (auto it = tokens_.begin(); it != tokens_.end(); ) {
    if (now > it->second.expireAt) it = tokens_.erase(it);
    else ++it;
  }
}

} // namespace http::session
