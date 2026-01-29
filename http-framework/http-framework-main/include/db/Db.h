#pragma once
#include <memory>
#include <string>

#include <mysql_driver.h>
#include <mysql_connection.h>

namespace http::db {

class Db {
public:
  Db(std::string host, std::string user, std::string pass, std::string schema);

  // 从环境变量创建（支持 .env 导出的 HTTP_DB_*）
  // 读取：HTTP_DB_HOST, HTTP_DB_PORT, HTTP_DB_USER, HTTP_DB_PASS, HTTP_DB_NAME
  static std::unique_ptr<Db> fromEnv();

  bool ok() const { return conn_ != nullptr; }
  sql::Connection* conn() const { return conn_.get(); }

private:
  std::unique_ptr<sql::Connection> conn_;
};

} // namespace http::db
