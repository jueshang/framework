#pragma once


#include "router/Router.h"
#include "repo/UserRepository.h"


#include <memory>


namespace http::user {


// 返回一个配置好 /register /login 的子路由
std::shared_ptr<http::router::Router> buildUserRouter(http::repo::UserRepository* repo);


} // namespace http::user
