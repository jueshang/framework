#include "db/Db.h"
#include <cppconn/exception.h>
#include <cstdlib>
#include <iostream>

namespace http::db {

static std::string getenvOr(const char* key, const char* def) {
  const char* v = std::getenv(key);
  return v ? std::string(v) : std::string(def);
}

Db::Db(std::string host, std::string user, std::string pass, std::string schema) {
  try {
    auto* driver = sql::mysql::get_mysql_driver_instance();
    conn_.reset(driver->connect(host, user, pass));
    conn_->setSchema(schema);
  } catch (const sql::SQLException& e) {
    std::cerr << "[DB] connect failed: " << e.what() << "\n";
    conn_.reset();
  }
}

std::unique_ptr<Db> Db::fromEnv() {
  std::string host = getenvOr("HTTP_DB_HOST", "tcp://127.0.0.1:3306");
  std::string port = getenvOr("HTTP_DB_PORT", "");
  std::string user = getenvOr("HTTP_DB_USER", "httpuser");
  std::string pass = getenvOr("HTTP_DB_PASS", "");
  std::string name = getenvOr("HTTP_DB_NAME", "httpdb");

  // host 允许两种写法：
  // 1) HTTP_DB_HOST=tcp://127.0.0.1:3306（完整 DSN）
  // 2) HTTP_DB_HOST=127.0.0.1  + HTTP_DB_PORT=3306
  if (host.rfind("tcp://", 0) != 0) {
    if (!port.empty()) host = "tcp://" + host + ":" + port;
    else host = "tcp://" + host + ":3306";
  } else {
    if (!port.empty()) {
      // 如果 host 已经带 tcp://，我们就不强行拼 port，避免重复
    }
  }

  std::cerr << "[DB] using host=" << host << " user=" << user << " schema=" << name << "\n";
  return std::make_unique<Db>(host, user, pass, name);
}

} // namespace http::db
