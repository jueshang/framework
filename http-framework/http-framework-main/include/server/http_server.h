#pragma once

#include "router/Router.h"
#include "middleware/MiddlewareChain.h"

#include <memory>
#include <string>

namespace http::server {

class HttpServer {
public:
  explicit HttpServer(int port);

  void setRouter(std::shared_ptr<http::router::Router> router);

  // 老接口：全局 middleware
  void use(std::shared_ptr<http::middleware::Middleware> m);

  // ✅ 新接口：按前缀生效
  void use(std::string prefix, std::shared_ptr<http::middleware::Middleware> m);

  int run();

private:
  int port_{8080};
  std::shared_ptr<http::router::Router> router_;

  http::middleware::MiddlewareChain middleware_;

  int createListenSocket(int port);
  bool recvHttpMessage(int fd, std::string* outRaw);
};

} // namespace http::server
