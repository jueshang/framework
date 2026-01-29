#pragma once
#include "http/http_request.h"
#include "http/http_response.h"

namespace http::middleware {

class Middleware {
public:
  virtual ~Middleware() = default;

  // 返回 true 表示继续；返回 false 表示中断（resp 已经写好）
  virtual bool handle(const http::HttpRequest& req, http::HttpResponse* resp) = 0;
};

} // namespace http::middleware
