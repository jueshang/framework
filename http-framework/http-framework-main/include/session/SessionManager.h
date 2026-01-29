#pragma once
#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

namespace http::session {

class SessionManager {
public:
  // 单例（最小侵入，便于 middleware/handler 直接用）
  static SessionManager& instance();

  // 创建 token（默认 TTL 24h）
  std::string createToken(const std::string& username, int ttlSeconds = 24 * 3600);

  // 校验 token，成功返回 username，否则返回 nullopt
  std::optional<std::string> validate(const std::string& token);

  // 退出登录/撤销 token
  void revoke(const std::string& token);

  // 清理过期 token（可选调用）
  void cleanupExpired();

private:
  SessionManager() = default;

  struct Entry {
    std::string username;
    std::chrono::steady_clock::time_point expireAt;
  };

  std::mutex mu_;
  std::unordered_map<std::string, Entry> tokens_;

  static std::string randomTokenHex(size_t bytes);
};

} // namespace http::session
