#include "http/http_response.h"
#include <sstream>

namespace http {

const char* HttpResponse::reasonPhrase(HttpStatusCode code) {
  switch (code) {
    case k200Ok: return "OK";
    case k201Created: return "Created";
    case k204NoContent: return "No Content";

    case k400BadRequest: return "Bad Request";
    case k401Unauthorized: return "Unauthorized";
    case k403Forbidden: return "Forbidden";
    case k404NotFound: return "Not Found";
    case k405MethodNotAllowed: return "Method Not Allowed";
    case k409Conflict: return "Conflict";

    case k500InternalServerError: return "Internal Server Error";
    default: return "OK";
  }
}

static bool hasHeader(const std::unordered_map<std::string, std::string>& h, const std::string& k) {
  return h.find(k) != h.end();
}

std::string HttpResponse::toString() const {
  std::ostringstream out;
  out << "HTTP/1.1 " << static_cast<int>(statusCode_) << " " << statusMessage_ << "\r\n";

  // 默认 Content-Type（如果业务没写）
  if (!hasHeader(headers_, "Content-Type")) {
    out << "Content-Type: text/plain; charset=utf-8\r\n";
  }

  out << "Content-Length: " << body_.size() << "\r\n";
  out << "Connection: close\r\n";

  // 多 Set-Cookie
  for (const auto& c : cookies_) {
    out << "Set-Cookie: " << c << "\r\n";
  }

  for (const auto& kv : headers_) {
    if (kv.first == "Set-Cookie") continue; // 防御：避免外部手写 Set-Cookie
    out << kv.first << ": " << kv.second << "\r\n";
  }

  out << "\r\n";
  out << body_;
  return out.str();
}

} // namespace http
