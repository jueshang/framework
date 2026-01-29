#include "router/Router.h"
#include "router/RouterHandler.h"
#include "server/http_server.h"
#include "middleware/AuthMiddleware.h"
#include "middleware/CorsMiddleware.h"

#include "db/Db.h"
#include "repo/UserRepository.h"
#include "user/user_router.h"

#include <iostream>
#include <memory>

using namespace http;

class RootHandler : public router::RouterHandler {
public:
  void handle(const HttpRequest&, HttpResponse* resp) override {
    resp->setStatusCode(HttpResponse::k200Ok);
    resp->setBody("ok\n");
  }
};

class MixPostHandler : public router::RouterHandler {
public:
  void handle(const HttpRequest&, HttpResponse* resp) override {
    resp->setStatusCode(HttpResponse::k200Ok);
    resp->setBody("mix post ok\n");
  }
};

class GomokuMoveHandler : public router::RouterHandler {
public:
  void handle(const HttpRequest&, HttpResponse* resp) override {
    resp->setStatusCode(HttpResponse::k200Ok);
    resp->setBody("gomoku move\n");
  }
};

int main() {
  auto router = std::make_shared<router::Router>();

  router->get("/", std::make_shared<RootHandler>());

  // /mix 用来验收 Allow: GET, POST
  router->get("/mix", std::make_shared<RootHandler>());
  router->post("/mix", std::make_shared<MixPostHandler>());

  // 单方法路由（验收 Allow: POST 等）
  router->post("/gomoku/move", std::make_shared<GomokuMoveHandler>());

  // mount /user
  auto db = http::db::Db::fromEnv();
  if (!db || !db->ok()) {
    std::cerr << "[ERR] DB init failed (check .env HTTP_DB_*)\n";
    return 2;
  }
  http::repo::UserRepository userRepo(db.get());
  router->mount("/user", http::user::buildUserRouter(&userRepo));

  server::HttpServer server(8080);
  server.setRouter(router);

  // ✅ CORS 全局（必须在 Auth 之前）
  server.use(std::make_shared<http::middleware::CorsMiddleware>());

  // ✅ Auth 只对 /user 和 /gomoku 生效，别拦 /mix
  server.use("/user", std::make_shared<http::middleware::AuthMiddleware>());
  server.use("/gomoku", std::make_shared<http::middleware::AuthMiddleware>());

  return server.run();
}
