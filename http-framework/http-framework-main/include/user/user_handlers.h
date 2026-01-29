#pragma once

#include "router/RouterHandler.h"
#include "repo/UserRepository.h"
#include "utils/JsonUtil.h"
#include "utils/JsonResp.h"
#include "http/http_request.h"
#include "http/http_response.h"
#include "session/SessionManager.h"

#include <cctype>
#include <openssl/sha.h>
#include <iomanip>
#include <sstream>
#include <string>

namespace http::user {

// ---- helpers ----
static inline std::string sha256Hex(const std::string& s) {
  unsigned char hash[SHA256_DIGEST_LENGTH];
  SHA256(reinterpret_cast<const unsigned char*>(s.data()), s.size(), hash);

  std::ostringstream out;
  out << std::hex << std::setfill('0');
  for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
    out << std::setw(2) << static_cast<int>(hash[i]);
  }
  return out.str();
}

static inline std::string extractBearerToken(const http::HttpRequest& req) {
  std::string auth = req.getHeader("Authorization");
  const std::string prefix = "Bearer ";
  if (auth.rfind(prefix, 0) != 0) return "";
  return auth.substr(prefix.size());
}

static inline std::string extractTokenBearerOrCookie(const http::HttpRequest& req) {
  std::string t = extractBearerToken(req);
  if (!t.empty()) return t;
  return req.getCookie("sid");
}

// ---- POST /user/register (mounted: /register) ----
class UserRegisterHandler : public http::router::RouterHandler {
public:
  explicit UserRegisterHandler(http::repo::UserRepository* repo) : repo_(repo) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    if (!repo_) { http::utils::writeJson(resp, 500, 5000, "repo not ready"); return; }

    json input;
    std::string err;
    if (!http::utils::tryParseJson(req.body(), &input, &err)) {
      http::utils::writeJson(resp, 400, 4000, "invalid json", {{"detail", err}});
      return;
    }

    std::string username = input.value("username", "");
    std::string password = input.value("password", "");
    if (username.empty() || password.empty()) {
      http::utils::writeJson(resp, 400, 4000, "username/password required");
      return;
    }
    if (username.size() > 64) { http::utils::writeJson(resp, 400, 4000, "username too long"); return; }
    if (password.size() < 6) { http::utils::writeJson(resp, 400, 4000, "password too short"); return; }

    try {
      if (repo_->userExists(username)) {
        http::utils::writeJson(resp, 409, 1001, "user already exists");
        return;
      }
      if (!repo_->createUser(username, sha256Hex(password))) {
        http::utils::writeJson(resp, 500, 5000, "db insert failed");
        return;
      }
      http::utils::writeJson(resp, 200, 0, "ok", {{"username", username}});
    } catch (const std::exception& e) {
      http::utils::writeJson(resp, 500, 5000, "exception", {{"detail", e.what()}});
    }
  }

private:
  http::repo::UserRepository* repo_;
};

// ---- POST /user/login (mounted: /login) ----
class UserLoginHandler : public http::router::RouterHandler {
public:
  explicit UserLoginHandler(http::repo::UserRepository* repo) : repo_(repo) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    if (!repo_) { http::utils::writeJson(resp, 500, 5000, "repo not ready"); return; }

    json input;
    std::string err;
    if (!http::utils::tryParseJson(req.body(), &input, &err)) {
      http::utils::writeJson(resp, 400, 4000, "invalid json", {{"detail", err}});
      return;
    }

    std::string username = input.value("username", "");
    std::string password = input.value("password", "");
    if (username.empty() || password.empty()) {
      http::utils::writeJson(resp, 400, 4000, "username/password required");
      return;
    }

    try {
      auto stored = repo_->getPasswordHash(username);
      if (!stored.has_value() || stored.value() != sha256Hex(password)) {
        http::utils::writeJson(resp, 401, 1002, "invalid username/password");
        return;
      }

      std::string token = http::session::SessionManager::instance().createToken(username);

      // ✅ Cookie 安全：SameSite=Lax（HTTP 阶段先不加 Secure）
      resp->setCookie("sid=" + token + "; Path=/; Max-Age=86400; HttpOnly; SameSite=Lax");

      http::utils::writeJson(resp, 200, 0, "ok", {
        {"username", username},
        {"token", token},
        {"token_type", "Bearer"},
        {"expires_in", 24 * 3600}
      });
    } catch (const std::exception& e) {
      http::utils::writeJson(resp, 500, 5000, "exception", {{"detail", e.what()}});
    }
  }

private:
  http::repo::UserRepository* repo_;
};

// ---- GET /user/me (mounted: /me) ----
// ✅ 不重复 validate：直接读 AuthMiddleware 注入的 username
class UserMeHandler : public http::router::RouterHandler {
public:
  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    std::string username = req.getAttr("username");
    if (username.empty()) { http::utils::writeJson(resp, 401, 2001, "unauthorized"); return; }
    http::utils::writeJson(resp, 200, 0, "ok", {{"username", username}});
  }
};

// ---- POST /user/logout (mounted: /logout) ----
class UserLogoutHandler : public http::router::RouterHandler {
public:
  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    std::string token = extractTokenBearerOrCookie(req);
    if (token.empty()) { http::utils::writeJson(resp, 401, 2001, "unauthorized"); return; }

    http::session::SessionManager::instance().revoke(token);

    // ✅ 同步清 cookie（SameSite 也带上，保持一致）
    resp->setCookie("sid=; Path=/; Max-Age=0; HttpOnly; SameSite=Lax");

    http::utils::writeJson(resp, 200, 0, "ok");
  }
};

} // namespace http::user
