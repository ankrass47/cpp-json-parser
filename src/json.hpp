#pragma once
#include <string>
#include <variant>
#include <vector>
#include <map>
#include <stdexcept>

namespace json {

struct Value; // forward

using Null   = std::monostate;
using Bool   = bool;
using Number = double;
using String = std::string;
using Array  = std::vector<Value>;
using Object = std::map<std::string, Value>;

struct Value {
  std::variant<Null, Bool, Number, String, Array, Object> data;

  Value() : data(Null{}) {}
  Value(Null) : data(Null{}) {}
  Value(Bool b) : data(b) {}
  Value(Number n) : data(n) {}
  Value(String s) : data(std::move(s)) {}
  Value(Array a) : data(std::move(a)) {}
  Value(Object o) : data(std::move(o)) {}
};

struct ParseError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

Value parse(const std::string& input);
std::string stringify(const Value& v);
std::string stringify_pretty(const Value& v, int indent = 2);


} // namespace json
