#pragma once
#include "http/http_request.h"
#include "http/http_response.h"

namespace http::router {

// 所有业务处理器都实现这个接口
class RouterHandler {
public:
  virtual ~RouterHandler() = default;
  virtual void handle(const http::HttpRequest& req, http::HttpResponse* resp) = 0;
};

} // namespace http::router
