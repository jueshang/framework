#pragma once
#include "router/Router.h"

#include <memory>

namespace gomoku {

class RootHandler : public http::router::RouterHandler {
public:
  void handle(const http::HttpRequest&, http::HttpResponse* resp) override {
    resp->setStatusCode(http::HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->addHeader("Content-Type", "text/plain; charset=utf-8");
    resp->setBody("welcome /gomoku\n");
  }
};

inline std::shared_ptr<http::router::Router> buildRouter() {
  auto r = std::make_shared<http::router::Router>();
  r->get("/gomoku", std::make_shared<RootHandler>());
  return r;
}

} // namespace gomoku
