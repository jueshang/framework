#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace http {

class HttpResponse {
public:
  enum HttpStatusCode {
    k200Ok = 200,
    k201Created = 201,
    k204NoContent = 204,

    k400BadRequest = 400,
    k401Unauthorized = 401,
    k403Forbidden = 403,
    k404NotFound = 404,
    k405MethodNotAllowed = 405,
    k409Conflict = 409,

    k500InternalServerError = 500,
  };

  static const char* reasonPhrase(HttpStatusCode code);

  void setStatusCode(HttpStatusCode code) {
    statusCode_ = code;
    statusMessage_ = reasonPhrase(code);
  }
  void setStatusMessage(std::string msg) { statusMessage_ = std::move(msg); }
  void setBody(std::string body) { body_ = std::move(body); }

  // headers：单值（除 Set-Cookie）
  void addHeader(std::string k, std::string v) { headers_[std::move(k)] = std::move(v); }

  // ✅ 多 Set-Cookie：不覆盖
  void setCookie(const std::string& cookieLine) { cookies_.push_back(cookieLine); }

  std::string toString() const;

private:
  HttpStatusCode statusCode_{k200Ok};
  std::string statusMessage_{"OK"};
  std::unordered_map<std::string, std::string> headers_;
  std::vector<std::string> cookies_;
  std::string body_;
};

} // namespace http
