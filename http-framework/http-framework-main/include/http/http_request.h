#pragma once
#include <string>
#include <unordered_map>

namespace http {

class HttpRequest {
public:
  enum class Method { kGet, kPost, kPut, kDelete, kOptions, kUnknown };

  void setMethod(Method m) { method_ = m; }

  // ✅ setPath 时自动拆分 query：path_ 存纯路径，query_ 存键值对
  void setPath(std::string p);

  void setVersion(std::string v) { version_ = std::move(v); }
  void setBody(std::string b) { body_ = std::move(b); }

  Method method() const { return method_; }
  const std::string& path() const { return path_; }
  const std::string& version() const { return version_; }
  const std::string& body() const { return body_; }

  void addHeader(std::string k, std::string v);
  std::string getHeader(const std::string& k) const;

  // 从 Cookie header 里取某个 cookie 的值（取不到返回空）
  std::string getCookie(const std::string& name) const;

  static Method parseMethod(const std::string& s);

  // ====== Query API ======
  std::string query(const std::string& key) const {
    auto it = query_.find(key);
    return it == query_.end() ? "" : it->second;
  }
  const std::unordered_map<std::string, std::string>& queryMap() const { return query_; }

  // ====== Request Context（中间件注入的“当前用户”等）======
  void setAttr(const std::string& key, const std::string& value) const { attrs_[key] = value; }
  std::string getAttr(const std::string& key) const {
    auto it = attrs_.find(key);
    return it == attrs_.end() ? "" : it->second;
  }

private:
  Method method_{Method::kUnknown};
  std::string path_{"/"};
  std::string version_{"HTTP/1.1"};
  std::unordered_map<std::string, std::string> headers_;
  std::string body_;

  // ✅ query string parsed
  std::unordered_map<std::string, std::string> query_;

  mutable std::unordered_map<std::string, std::string> attrs_;
};

} // namespace http
