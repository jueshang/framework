#pragma once
#include "middleware/Middleware.h"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace http::middleware {

class MiddlewareChain {
public:
  // 兼容老接口：全局生效
  void use(std::shared_ptr<Middleware> m) {
    chain_.push_back({{}, std::move(m)}); // empty prefix => global
  }

  // ✅ 新接口：按前缀生效（/user, /gomoku 等）
  void use(std::string prefix, std::shared_ptr<Middleware> m) {
    chain_.push_back({std::move(prefix), std::move(m)});
  }

  // next：最终处理器（一般是 router->route）
  bool run(const http::HttpRequest& req, http::HttpResponse* resp,
           const std::function<bool(const http::HttpRequest&, http::HttpResponse*)>& next) const {
    for (const auto& item : chain_) {
      if (!item.m) continue;

      // prefix 为空 => 全局；否则按路径前缀过滤
      if (!item.prefix.empty()) {
        const std::string& p = req.path();
        const std::string& pre = item.prefix;

        bool hit = false;
        if (p == pre) hit = true;
        else if (p.size() > pre.size() && p.compare(0, pre.size(), pre) == 0 && p[pre.size()] == '/') hit = true;
        if (!hit) continue;
      }

      if (!item.m->handle(req, resp)) return true; // 中断：约定中断时已写 resp
    }
    return next(req, resp);
  }

private:
  struct Item {
    std::string prefix; // empty => global
    std::shared_ptr<Middleware> m;
  };
  std::vector<Item> chain_;
};

} // namespace http::middleware
