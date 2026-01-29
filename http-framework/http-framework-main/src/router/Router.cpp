#include "router/Router.h"
#include "http/http_response.h"
#include "utils/JsonResp.h"

#include <string>
#include <unordered_map>

namespace http::router {

static bool startsWith(const std::string& s, const std::string& prefix) {
  return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

static std::string stripPrefixToSubPath(const std::string& path, const std::string& prefix) {
  if (!startsWith(path, prefix)) return path;

  std::string sub = path.substr(prefix.size());
  if (sub.empty()) return "/";

  if (sub[0] != '/') sub = "/" + sub;
  if (sub == "/") return "/";

  return sub;
}

static void write405(http::HttpResponse* resp, const std::string& allow) {
  resp->addHeader("Allow", allow);
  nlohmann::json data;
  data["allow"] = allow;
  http::utils::writeJson(resp, 405, 405, "method not allowed", data);
}

static void addToken(std::string* allow, const std::string& token) {
  if (allow->empty()) { *allow = token; return; }
  if (allow->find(token) != std::string::npos) return;
  *allow += ", ";
  *allow += token;
}

static std::string allowForPath(
  const std::string& path,
  const std::unordered_map<std::string, std::shared_ptr<RouterHandler>>& getMap,
  const std::unordered_map<std::string, std::shared_ptr<RouterHandler>>& postMap,
  const std::unordered_map<std::string, std::shared_ptr<RouterHandler>>& putMap,
  const std::unordered_map<std::string, std::shared_ptr<RouterHandler>>& delMap,
  const std::unordered_map<std::string, std::shared_ptr<RouterHandler>>& optMap) {

  bool hasAny = (getMap.count(path) || postMap.count(path) || putMap.count(path) || delMap.count(path) || optMap.count(path));
  if (!hasAny) return {};

  std::string allow;
  if (getMap.count(path)) addToken(&allow, "GET");
  if (postMap.count(path)) addToken(&allow, "POST");
  if (putMap.count(path)) addToken(&allow, "PUT");
  if (delMap.count(path)) addToken(&allow, "DELETE");
  if (optMap.count(path)) addToken(&allow, "OPTIONS");
  return allow;
}

static void mergeAllow(std::string* dst, const std::string& src) {
  if (src.empty()) return;
  if (dst->empty()) { *dst = src; return; }

  size_t pos = 0;
  while (pos < src.size()) {
    while (pos < src.size() && (src[pos] == ' ' || src[pos] == ',')) ++pos;
    if (pos >= src.size()) break;

    size_t end = pos;
    while (end < src.size() && src[end] != ',') ++end;

    std::string token = src.substr(pos, end - pos);
    while (!token.empty() && token.front() == ' ') token.erase(token.begin());
    while (!token.empty() && token.back() == ' ') token.pop_back();

    if (!token.empty()) addToken(dst, token);

    pos = end + 1;
  }
}

RouteResult Router::route(const http::HttpRequest& req, http::HttpResponse* resp) const {
  RouteResult rr;
  if (!resp) return rr;

  const std::string& path = req.path();

  // 1) 精确命中：按方法分发
  switch (req.method()) {
    case http::HttpRequest::Method::kGet: {
      auto it = getHandlers_.find(path);
      if (it != getHandlers_.end()) {
        rr.pathMatched = true;
        it->second->handle(req, resp);
        rr.handled = true;
        return rr;
      }
      break;
    }
    case http::HttpRequest::Method::kPost: {
      auto it = postHandlers_.find(path);
      if (it != postHandlers_.end()) {
        rr.pathMatched = true;
        it->second->handle(req, resp);
        rr.handled = true;
        return rr;
      }
      break;
    }
    case http::HttpRequest::Method::kPut: {
      auto it = putHandlers_.find(path);
      if (it != putHandlers_.end()) {
        rr.pathMatched = true;
        it->second->handle(req, resp);
        rr.handled = true;
        return rr;
      }
      break;
    }
    case http::HttpRequest::Method::kDelete: {
      auto it = deleteHandlers_.find(path);
      if (it != deleteHandlers_.end()) {
        rr.pathMatched = true;
        it->second->handle(req, resp);
        rr.handled = true;
        return rr;
      }
      break;
    }
    case http::HttpRequest::Method::kOptions: {
      auto it = optionsHandlers_.find(path);
      if (it != optionsHandlers_.end()) {
        rr.pathMatched = true;
        it->second->handle(req, resp);
        rr.handled = true;
        return rr;
      }
      break;
    }
    default:
      break;
  }

  // 2) 统一聚合 allow：本层 allow 也先放进 mergedAllow，不要直接 return
  std::string mergedAllow;
  {
    std::string allow = allowForPath(path, getHandlers_, postHandlers_, putHandlers_, deleteHandlers_, optionsHandlers_);
    if (!allow.empty()) {
      rr.pathMatched = true;
      mergeAllow(&mergedAllow, allow);
    }
  }

  // 3) mount 子路由：继续聚合 allow
  for (const auto& m : mounts_) {
    if (!m.sub) continue;
    if (m.prefix.empty() || m.prefix == "/") continue;

    const std::string& pfx = m.prefix;

    bool hit = false;
    if (path == pfx) hit = true;
    else if (startsWith(path, pfx + "/")) hit = true;
    if (!hit) continue;

    http::HttpRequest child = req;
    child.setPath(stripPrefixToSubPath(path, pfx));

    RouteResult cr = m.sub->route(child, resp);

    if (cr.handled) {
      rr.handled = true;
      rr.pathMatched = true;
      return rr;
    }

    if (cr.pathMatched) {
      rr.pathMatched = true;
      mergeAllow(&mergedAllow, cr.allow);
    }
  }

  // 4) 有 allow 就统一写 405
  if (!mergedAllow.empty()) {
    write405(resp, mergedAllow);
    rr.handled = true;
    rr.pathMatched = true;
    return rr;
  }

  // 5) 没处理
  return rr;
}

} // namespace http::router
