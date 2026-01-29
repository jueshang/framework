#include "http/http_parser.h"
#include <cctype>
#include <sstream>
#include <string>

namespace http {

static inline std::string trim(std::string s) {
  while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
  size_t i = 0;
  while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) i++;
  return s.substr(i);
}

static int parseContentLength(const HttpRequest& req) {
  std::string v = req.getHeader("Content-Length");
  if (v.empty()) return 0;
  // 只允许数字
  for (char c : v) if (!std::isdigit(static_cast<unsigned char>(c))) return -1;
  try {
    return std::stoi(v);
  } catch (...) {
    return -1;
  }
}

bool parseHttpRequest(const std::string& raw, HttpRequest* outReq) {
  if (!outReq) return false;

  // 1) 找到 header 结束位置
  const std::string sep = "\r\n\r\n";
  auto pos = raw.find(sep);
  if (pos == std::string::npos) return false;

  std::string headerPart = raw.substr(0, pos);
  std::string bodyPart = raw.substr(pos + sep.size());

  std::istringstream in(headerPart);
  std::string line;

  // 2) 请求行
  if (!std::getline(in, line)) return false;
  line = trim(line);
  if (line.empty()) return false;

  std::istringstream first(line);
  std::string methodStr, path, version;
  if (!(first >> methodStr >> path >> version)) return false;

  outReq->setMethod(HttpRequest::parseMethod(methodStr));
  outReq->setPath(path);
  outReq->setVersion(version);

  // 3) headers
  while (std::getline(in, line)) {
    line = trim(line);
    if (line.empty()) break;
    auto p = line.find(':');
    if (p == std::string::npos) continue;
    std::string key = trim(line.substr(0, p));
    std::string val = trim(line.substr(p + 1));
    outReq->addHeader(key, val);
  }

  // 4) body：按 Content-Length 截取
  int len = parseContentLength(*outReq);
  if (len < 0) return false; // 非法 Content-Length
  if (len == 0) {
    outReq->setBody("");
    return true;
  }

  if (static_cast<int>(bodyPart.size()) < len) {
    // 这个 demo 版本：如果一次 recv 没收齐 body，就认为解析失败
    // 后面我们会改成循环 recv 直到收够 len
    return false;
  }

  outReq->setBody(bodyPart.substr(0, static_cast<size_t>(len)));
  return true;
}

} // namespace http
