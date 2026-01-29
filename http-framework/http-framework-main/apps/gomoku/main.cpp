#include "server/http_server.h"
#include "app/app.h"

#include "db/Db.h"
#include "repo/UserRepository.h"
#include "user/user_router.h"

#include "middleware/CorsMiddleware.h"
#include "middleware/AuthMiddleware.h"

#include <cstdlib>
#include <iostream>
#include <memory>

int main(int argc, char* argv[]) {
  int port = 8080;
  if (argc > 1) port = std::atoi(argv[1]);

  // 1) DB: fromEnv() 负责读取环境变量并连接
  auto db = http::db::Db::fromEnv();
  if (!db || !db->ok()) {
    std::cerr << "[ERR] DB init failed (check .env HTTP_DB_*)\n";
    return 1;
  }

  // 2) Repo：注入 db 指针
  http::repo::UserRepository userRepo(db.get());

  // 3) App + Router 装配
  http::app::App app;
  app.mount("/user", http::user::buildUserRouter(&userRepo));

  // TODO: mount gomoku routes
  // app.mount("/gomoku", buildGomokuRouter(...));

  // 4) Server
  http::server::HttpServer server(port);
  server.setRouter(app.router());

  // ✅ CORS 全局：必须在 Auth 之前（否则 OPTIONS 可能被 401 拦）
  server.use(std::make_shared<http::middleware::CorsMiddleware>());

  // 5) Middleware（按前缀生效）
  server.use("/user", std::make_shared<http::middleware::AuthMiddleware>());
  server.use("/gomoku", std::make_shared<http::middleware::AuthMiddleware>());

  return server.run();
}
