#include "utils/JsonUtil.h"

namespace http::utils {

bool tryParseJson(const std::string& text, json* out, std::string* err) {
  if (!out) return false;
  try {
    *out = json::parse(text);
    return true;
  } catch (const std::exception& e) {
    if (err) *err = e.what();
    return false;
  }
}

} // namespace http::utils
