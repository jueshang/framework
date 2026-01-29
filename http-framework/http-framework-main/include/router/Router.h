#pragma once
#include "router/RouterHandler.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace http::router {

struct RouteResult {
  bool handled{false};
  bool pathMatched{false};
  std::string allow;
};

class Router {
public:
  void get(const std::string& path, std::shared_ptr<RouterHandler> handler) {
    getHandlers_[path] = std::move(handler);
  }
  void post(const std::string& path, std::shared_ptr<RouterHandler> handler) {
    postHandlers_[path] = std::move(handler);
  }
  void put(const std::string& path, std::shared_ptr<RouterHandler> handler) {
    putHandlers_[path] = std::move(handler);
  }
  void del(const std::string& path, std::shared_ptr<RouterHandler> handler) {
    deleteHandlers_[path] = std::move(handler);
  }
  void options(const std::string& path, std::shared_ptr<RouterHandler> handler) {
    optionsHandlers_[path] = std::move(handler);
  }

  void mount(std::string prefix, std::shared_ptr<Router> sub) {
    mounts_.push_back({std::move(prefix), std::move(sub)});
  }

  RouteResult route(const http::HttpRequest& req, http::HttpResponse* resp) const;

private:
  std::unordered_map<std::string, std::shared_ptr<RouterHandler>> getHandlers_;
  std::unordered_map<std::string, std::shared_ptr<RouterHandler>> postHandlers_;
  std::unordered_map<std::string, std::shared_ptr<RouterHandler>> putHandlers_;
  std::unordered_map<std::string, std::shared_ptr<RouterHandler>> deleteHandlers_;
  std::unordered_map<std::string, std::shared_ptr<RouterHandler>> optionsHandlers_;

  struct MountPoint {
    std::string prefix;
    std::shared_ptr<Router> sub;
  };
  std::vector<MountPoint> mounts_;
};

} // namespace http::router
