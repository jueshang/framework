#pragma once
#include "middleware/Middleware.h"

#include <string>

namespace http::middleware {

// 默认策略：
// 1) 若有 Origin，则补 CORS 响应头
// 2) 若为 OPTIONS，则直接 204 短路（不进 Router）
class CorsMiddleware : public Middleware {
public:
  bool handle(const http::HttpRequest& req, http::HttpResponse* resp) override {
    const std::string origin = req.getHeader("Origin");

    // 先处理 CORS 头（如果是浏览器跨域请求）
    if (!origin.empty()) {
      // 开发联调默认：回显 Origin（更适合后续 credentials/cookie 场景）
      resp->addHeader("Access-Control-Allow-Origin", origin);

      // 允许的方法：按框架已支持的来
      resp->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");

      // 允许的请求头：优先回显预检请求声明的 headers
      const std::string reqHdr = req.getHeader("Access-Control-Request-Headers");
      if (!reqHdr.empty()) {
        resp->addHeader("Access-Control-Allow-Headers", reqHdr);
        resp->addHeader("Vary", "Origin, Access-Control-Request-Headers");
      } else {
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
        resp->addHeader("Vary", "Origin");
      }

      // 预检缓存（可选）
      resp->addHeader("Access-Control-Max-Age", "600");

      // 如果你后面要用 cookie/session（credentials），打开这一行：
      // resp->addHeader("Access-Control-Allow-Credentials", "true");
    }

    // 预检请求：直接短路
    if (req.method() == http::HttpRequest::Method::kOptions) {
      resp->setStatusCode(http::HttpResponse::k204NoContent);
      resp->setBody("");
      return false;
    }

    return true;
  }
};

} // namespace http::middleware
