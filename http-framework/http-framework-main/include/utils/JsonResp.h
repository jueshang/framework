#pragma once
#include "http/http_response.h"
#include <nlohmann/json.hpp>
#include <string>

namespace http::utils {

// httpStatus：HTTP 状态码（如 200/400/401/404/405/500）
// code：业务码（0 表示成功）
// msg：业务信息
// data：可选对象/数组
inline void writeJson(http::HttpResponse* resp,
                      int httpStatus,
                      int code,
                      const std::string& msg,
                      const nlohmann::json& data = nlohmann::json()) {
  nlohmann::json out;
  out["code"] = code;
  out["msg"] = msg;
  if (!data.is_null() && !data.empty()) out["data"] = data;

  // setStatusCode 内部会自动设置 reason phrase（如 401 Unauthorized）
  resp->setStatusCode(static_cast<http::HttpResponse::HttpStatusCode>(httpStatus));

  resp->addHeader("Content-Type", "application/json; charset=utf-8");
  resp->setBody(out.dump());
}

} // namespace http::utils
