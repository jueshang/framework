#include "http/http_response.h"
#include <iostream>

int main() {
  http::HttpResponse resp;
  resp.setStatusCode(http::HttpResponse::k200Ok);
  resp.setStatusMessage("OK");
  resp.setBody("hello, http framework\n");
  resp.addHeader("Content-Type", "text/plain");

  std::cout << resp.toString();
  return 0;
}
