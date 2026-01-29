#include "app/app.h"

namespace http::app {

App::App() : router_(std::make_shared<http::router::Router>()) {}

void App::mount(std::string prefix, std::shared_ptr<http::router::Router> sub) {
  router_->mount(std::move(prefix), std::move(sub));
}

} // namespace http::app
