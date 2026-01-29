#pragma once
#include "middleware/Middleware.h"
#include "http/http_request.h"
#include <iostream>

namespace http::middleware {

static inline const char* methodToStr(http::HttpRequest::Method m) {
  switch (m) {
    case http::HttpRequest::Method::kGet: return "GET";
    case http::HttpRequest::Method::kPost: return "POST";
    default: return "UNKNOWN";
  }
}

class LoggingMiddleware : public Middleware {
public:
  bool handle(const http::HttpRequest& req, http::HttpResponse* /*resp*/) override {
    std::cerr << "[REQ] method=" << methodToStr(req.method())
              << " path=" << req.path()
              << " body_len=" << req.body().size() << "\n";
    return true;
  }
};

} // namespace http::middleware
