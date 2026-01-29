#pragma once
#include "router/RouterHandler.h"

struct RootHandler : public http::router::RouterHandler {
  void handle(const http::HttpRequest&, http::HttpResponse* resp) override {
    resp->setStatusCode(http::HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->addHeader("Content-Type", "text/plain; charset=utf-8");
    resp->setBody("welcome, this is /\n");
  }
};

struct HealthHandler : public http::router::RouterHandler {
  void handle(const http::HttpRequest&, http::HttpResponse* resp) override {
    resp->setStatusCode(http::HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->addHeader("Content-Type", "text/plain; charset=utf-8");
    resp->setBody("OK\n");
  }
};

struct HelloHandler : public http::router::RouterHandler {
  void handle(const http::HttpRequest&, http::HttpResponse* resp) override {
    resp->setStatusCode(http::HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->addHeader("Content-Type", "text/plain; charset=utf-8");
    resp->setBody("hello from /hello\n");
  }
};

struct EchoHandler : public http::router::RouterHandler {
  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    // 直接把请求 body 回显
    resp->setStatusCode(http::HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->addHeader("Content-Type", "application/json; charset=utf-8");
    resp->setBody(req.body());
  }
};

#include "utils/JsonUtil.h"

struct EchoJsonHandler : public http::router::RouterHandler {
  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    json input;
    std::string err;
    bool ok = http::utils::tryParseJson(req.body(), &input, &err);

    if (!ok) {
      json out = {
        {"ok", false},
        {"error", "invalid json"},
        {"message", err}
      };
      resp->setStatusCode(static_cast<http::HttpResponse::HttpStatusCode>(400));
      resp->setStatusMessage("Bad Request");
      resp->addHeader("Content-Type", "application/json; charset=utf-8");
      resp->setBody(out.dump());
      return;
    }

    json out = {
      {"ok", true},
      {"received", input},
      {"len", req.body().size()}
    };

    resp->setStatusCode(http::HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->addHeader("Content-Type", "application/json; charset=utf-8");
    resp->setBody(out.dump());
  }
};

#include "session/SessionManager.h"
#include <unordered_map>

struct UserStore {
  // username -> password（教学版：明文保存，后面我们会讲加盐哈希）
  std::unordered_map<std::string, std::string> users;
};

static inline void setJson(http::HttpResponse* resp, int code, const std::string& msg, const nlohmann::json& j) {
  resp->setStatusCode(static_cast<http::HttpResponse::HttpStatusCode>(code));
  resp->setStatusMessage(msg);
  resp->addHeader("Content-Type", "application/json; charset=utf-8");
  resp->setBody(j.dump());
}

struct RegisterHandler : public http::router::RouterHandler {
  UserStore* store;
  explicit RegisterHandler(UserStore* s) : store(s) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    json input;
    std::string err;
    if (!http::utils::tryParseJson(req.body(), &input, &err)) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "invalid json"}, {"message", err}});
      return;
    }

    std::string u = input.value("username", "");
    std::string p = input.value("password", "");
    if (u.empty() || p.empty()) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "username/password required"}});
      return;
    }

    if (store->users.count(u)) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "user already exists"}});
      return;
    }

    store->users[u] = p;
    setJson(resp, 200, "OK", {{"ok", true}});
  }
};

struct LoginHandler : public http::router::RouterHandler {
  UserStore* store;
  http::session::SessionManager* sessions;
  explicit LoginHandler(UserStore* s, http::session::SessionManager* sm) : store(s), sessions(sm) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    json input;
    std::string err;
    if (!http::utils::tryParseJson(req.body(), &input, &err)) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "invalid json"}, {"message", err}});
      return;
    }

    std::string u = input.value("username", "");
    std::string p = input.value("password", "");
    auto it = store->users.find(u);
    if (it == store->users.end() || it->second != p) {
      setJson(resp, 401, "Unauthorized", {{"ok", false}, {"error", "invalid username/password"}});
      return;
    }

    std::string sid = sessions->createSession(u);
    // Cookie 最简：HttpOnly；后面会加 SameSite/Secure/Max-Age
    resp->setCookie("sid=" + sid + "; HttpOnly; Path=/");
    setJson(resp, 200, "OK", {{"ok", true}});
  }
};

struct MeHandler : public http::router::RouterHandler {
  http::session::SessionManager* sessions;
  explicit MeHandler(http::session::SessionManager* sm) : sessions(sm) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    std::string sid = req.getCookie("sid");
    if (sid.empty()) {
      setJson(resp, 401, "Unauthorized", {{"ok", false}, {"error", "no sid"}});
      return;
    }
    std::string user = sessions->getUserBySid(sid);
    if (user.empty()) {
      setJson(resp, 401, "Unauthorized", {{"ok", false}, {"error", "invalid sid"}});
      return;
    }
    setJson(resp, 200, "OK", {{"ok", true}, {"user", user}});
  }
};

struct LogoutHandler : public http::router::RouterHandler {
  http::session::SessionManager* sessions;
  explicit LogoutHandler(http::session::SessionManager* sm) : sessions(sm) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    std::string sid = req.getCookie("sid");
    if (!sid.empty()) sessions->removeSession(sid);

    // 清 cookie：Max-Age=0
    resp->setCookie("sid=; Max-Age=0; Path=/; HttpOnly");
    setJson(resp, 200, "OK", {{"ok", true}});
  }
};

// ===== DB version handlers (MySQL) =====
#include "repo/UserRepository.h"

struct RegisterDbHandler : public http::router::RouterHandler {
  http::repo::UserRepository* repo;
  explicit RegisterDbHandler(http::repo::UserRepository* r) : repo(r) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    json input;
    std::string err;
    if (!http::utils::tryParseJson(req.body(), &input, &err)) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "invalid json"}, {"message", err}});
      return;
    }

    std::string u = input.value("username", "");
    std::string p = input.value("password", "");
    if (u.empty() || p.empty()) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "username/password required"}});
      return;
    }

    if (!repo) {
      setJson(resp, 500, "Internal Server Error", {{"ok", false}, {"error", "repo not ready"}});
      return;
    }

    if (repo->userExists(u)) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "user already exists"}});
      return;
    }

    // 注意：这里暂时把明文当作 password_hash（后面我们再升级为真正的 hash）
    if (!repo->createUser(u, p)) {
      setJson(resp, 500, "Internal Server Error", {{"ok", false}, {"error", "db insert failed"}});
      return;
    }

    setJson(resp, 200, "OK", {{"ok", true}});
  }
};

struct LoginDbHandler : public http::router::RouterHandler {
  http::repo::UserRepository* repo;
  http::session::SessionManager* sessions;
  explicit LoginDbHandler(http::repo::UserRepository* r, http::session::SessionManager* sm) : repo(r), sessions(sm) {}

  void handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    using http::utils::json;

    json input;
    std::string err;
    if (!http::utils::tryParseJson(req.body(), &input, &err)) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "invalid json"}, {"message", err}});
      return;
    }

    std::string u = input.value("username", "");
    std::string p = input.value("password", "");
    if (u.empty() || p.empty()) {
      setJson(resp, 400, "Bad Request", {{"ok", false}, {"error", "username/password required"}});
      return;
    }

    if (!repo || !sessions) {
      setJson(resp, 500, "Internal Server Error", {{"ok", false}, {"error", "server not ready"}});
      return;
    }

    auto stored = repo->getPasswordHash(u);
    if (!stored.has_value() || stored.value() != p) {
      setJson(resp, 401, "Unauthorized", {{"ok", false}, {"error", "invalid username/password"}});
      return;
    }

    std::string sid = sessions->createSession(u);
    resp->setCookie("sid=" + sid + "; HttpOnly; Path=/");
    setJson(resp, 200, "OK", {{"ok", true}});
  }
};
