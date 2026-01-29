cmake_minimum_required(VERSION 3.16)
project(HTTPFramework LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_library(httpfw
  # http core
  src/http/http_response.cpp
  src/http/http_request.cpp
  src/http/http_parser.cpp


  # router
  src/router/Router.cpp


  # app + server
  src/app/app.cpp
  src/server/http_server.cpp


  # utils / session / db / repo
  src/utils/JsonUtil.cpp
  src/session/SessionManager.cpp
  src/db/Db.cpp
  src/repo/UserRepository.cpp


  # user module
  src/user/user_router.cpp
)


target_include_directories(httpfw PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)


# MySQL Connector/C++
target_link_libraries(httpfw PRIVATE mysqlcppconn)


# OpenSSL (for SHA256)
target_link_libraries(httpfw PRIVATE crypto)


add_executable(hello_server examples/hello_server.cpp)
target_link_libraries(hello_server PRIVATE httpfw)


add_executable(simple_http_server examples/simple_http_server.cpp)
target_link_libraries(simple_http_server PRIVATE httpfw)


add_executable(gomoku_server apps/gomoku/main.cpp)
target_link_libraries(gomoku_server PRIVATE httpfw)
target_include_directories(gomoku_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
