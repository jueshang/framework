#include "repo/UserRepository.h"
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>

namespace http::repo {

bool UserRepository::userExists(const std::string& username) const {
  if (!db_ || !db_->ok()) return false;

  std::unique_ptr<sql::PreparedStatement> stmt(
    db_->conn()->prepareStatement("SELECT 1 FROM users WHERE username=? LIMIT 1")
  );
  stmt->setString(1, username);
  std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
  return rs->next();
}

bool UserRepository::createUser(const std::string& username, const std::string& passwordHash) const {
  if (!db_ || !db_->ok()) return false;

  std::unique_ptr<sql::PreparedStatement> stmt(
    db_->conn()->prepareStatement("INSERT INTO users(username, password_hash) VALUES(?, ?)")
  );
  stmt->setString(1, username);
  stmt->setString(2, passwordHash);
  stmt->executeUpdate();
  return true;
}

std::optional<std::string> UserRepository::getPasswordHash(const std::string& username) const {
  if (!db_ || !db_->ok()) return std::nullopt;

  std::unique_ptr<sql::PreparedStatement> stmt(
    db_->conn()->prepareStatement("SELECT password_hash FROM users WHERE username=? LIMIT 1")
  );
  stmt->setString(1, username);
  std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
  if (!rs->next()) return std::nullopt;
  return rs->getString(1);
}

} // namespace http::repo
