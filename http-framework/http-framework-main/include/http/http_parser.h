#pragma once
#include "http/http_request.h"
#include <string>

namespace http {

// 解析成功返回 true；失败返回 false
bool parseHttpRequest(const std::string& raw, HttpRequest* outReq);

} // namespace http
