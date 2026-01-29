#pragma once
#include "router/Router.h"
#include <memory>
#include <string>

namespace http::app {

class App {
public:
  App();
  std::shared_ptr<http::router::Router> router() const { return router_; }

  // 挂载业务模块（子 Router）
  void mount(std::string prefix, std::shared_ptr<http::router::Router> sub);

private:
  std::shared_ptr<http::router::Router> router_;
};

} // namespace http::app
