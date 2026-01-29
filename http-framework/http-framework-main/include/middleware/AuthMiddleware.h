#pragma once
#include "middleware/Middleware.h"
#include "utils/JsonResp.h"
#include "session/SessionManager.h"

#include <cctype>
#include <iostream>
#include <string>

namespace http::middleware {

static inline std::string trimCopy(std::string s) {
  size_t i = 0;
  while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
  size_t j = s.size();
  while (j > i && std::isspace(static_cast<unsigned char>(s[j - 1]))) --j;
  return s.substr(i, j - i);
}

static inline std::string extractSidFromCookieHeader(const http::HttpRequest& req) {
  std::string ck = req.getHeader("Cookie");
  if (ck.empty()) ck = req.getHeader("cookie");
  if (ck.empty()) return "";

  size_t pos = 0;
  while (pos < ck.size()) {
    size_t semi = ck.find(';', pos);
    std::string part = (semi == std::string::npos) ? ck.substr(pos) : ck.substr(pos, semi - pos);
    part = trimCopy(part);

    size_t eq = part.find('=');
    if (eq != std::string::npos) {
      std::string k = trimCopy(part.substr(0, eq));
      std::string v = trimCopy(part.substr(eq + 1));
      if (k == "sid") return v;
    }

    if (semi == std::string::npos) break;
    pos = semi + 1;
  }
  return "";
}

static inline std::string extractBearer(const http::HttpRequest& req) {
  std::string auth = req.getHeader("Authorization");
  if (auth.empty()) auth = req.getHeader("authorization");
  const std::string prefix = "Bearer ";
  if (auth.rfind(prefix, 0) != 0) return "";
  return auth.substr(prefix.size());
}

static inline std::string extractTokenBearerOrCookie(const http::HttpRequest& req) {
  std::string t = extractBearer(req);
  if (!t.empty()) return t;

  t = req.getCookie("sid");
  if (!t.empty()) return t;

  return extractSidFromCookieHeader(req);
}

class AuthMiddleware : public Middleware {
public:
  bool handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    const std::string& path = req.path();

    // ✅ 只做“鉴权逻辑”，生效范围交给 server.use("/user", ...) / server.use("/gomoku", ...)
    // 白名单（在 /user 前缀下使用时）：注册/登录放行
    if (path == "/user/register") return true;
    if (path == "/user/login") return true;

    // 可选：如果你希望 /user/logout 也必须登录才能退出，就别放行；否则可放行
    // if (path == "/user/logout") return true;

    std::string token = extractTokenBearerOrCookie(req);
    if (token.empty()) {
      http::utils::writeJson(resp, 401, 2001, "unauthorized");
      return false;
    }

    auto u = http::session::SessionManager::instance().validate(token);
    if (!u.has_value()) {
      http::utils::writeJson(resp, 401, 2001, "unauthorized");
      return false;
    }

    // 注入当前用户
    req.setAttr("username", u.value());
    return true;
  }
};

} // namespace http::middleware
