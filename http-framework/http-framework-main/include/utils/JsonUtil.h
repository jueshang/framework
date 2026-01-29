#pragma once
#include <nlohmann/json.hpp>
#include <string>

namespace http::utils {

using json = nlohmann::json;

// 尝试解析 JSON：成功返回 true，失败返回 false 并输出错误信息
bool tryParseJson(const std::string& text, json* out, std::string* err);

} // namespace http::utils
