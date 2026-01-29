#include "user/user_router.h"
#include "user/user_handlers.h"

namespace http::user {

std::shared_ptr<http::router::Router> buildUserRouter(http::repo::UserRepository* repo) {
  auto r = std::make_shared<http::router::Router>();
  r->post("/register", std::make_shared<http::user::UserRegisterHandler>(repo));
  r->post("/login", std::make_shared<http::user::UserLoginHandler>(repo));
  r->get("/me", std::make_shared<http::user::UserMeHandler>());
  r->post("/logout", std::make_shared<http::user::UserLogoutHandler>());
  return r;
}

} // namespace http::user
