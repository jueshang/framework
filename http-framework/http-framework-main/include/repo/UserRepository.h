#pragma once
#include "db/Db.h"
#include <optional>
#include <string>

namespace http::repo {

class UserRepository {
public:
  explicit UserRepository(http::db::Db* db) : db_(db) {}

  bool userExists(const std::string& username) const;
  bool createUser(const std::string& username, const std::string& passwordHash) const;

  // 返回 password_hash；找不到返回 nullopt
  std::optional<std::string> getPasswordHash(const std::string& username) const;

private:
  http::db::Db* db_;
};

} // namespace http::repo
