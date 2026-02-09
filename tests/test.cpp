#include "json.hpp"
#include <iostream>
#include <cstdlib>

static void expect_ok(const std::string& s) {
  auto v = json::parse(s);
  (void)v;
}

static void expect_fail(const std::string& s) {
  try {
    auto v = json::parse(s);
    (void)v;
    std::cerr << "Expected fail but parsed: " << s << "\n";
    std::exit(1);
  } catch (const json::ParseError&) {
    // good
  }
}

int main() {
  expect_ok("null");
  expect_ok("true");
  expect_ok("false");
  expect_ok("123");
  expect_ok("-12.34");
  expect_ok("1e10");
  expect_ok("\"hello\\nworld\"");
  expect_ok("[1,2,3]");
  expect_ok("{\"a\":1,\"b\":[true,false,null]}");
  expect_ok(" { \"x\" : [ 1 , 2 , 3 ] , \"y\" : { \"z\" : 4 } } ");

  expect_fail("");
  expect_fail("[1,");
  expect_fail("{\"a\" 1}");
  expect_fail("\"unterminated");
  expect_fail("{\"a\":}");
  expect_fail("[,1]");

  std::cout << "All tests passed.\n";
  return 0;
}
