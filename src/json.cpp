#include "json.hpp"
#include <cctype>
#include <sstream>
#include <iomanip>

namespace json {

class Parser {
public:
  explicit Parser(const std::string& s) : src(s), i(0) {}

  Value parse_value() {
    skip_ws();
    if (eof()) error("Unexpected end of input");

    char c = peek();
    if (c == 'n') return parse_null();
    if (c == 't' || c == 'f') return parse_bool();
    if (c == '"') return Value(parse_string());
    if (c == '[') return Value(parse_array());
    if (c == '{') return Value(parse_object());
    if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return Value(parse_number());

    error(std::string("Unexpected character: ") + c);
    return {}; // unreachable
  }

  void expect_end() {
    skip_ws();
    if (!eof()) error("Trailing characters after valid JSON");
  }

private:
  const std::string& src;
  size_t i;

  bool eof() const { return i >= src.size(); }
  char peek() const { return src[i]; }
  char get() { return src[i++]; }

  [[noreturn]] void error(const std::string& msg) const {
    std::ostringstream oss;
    oss << "Parse error at index " << i << ": " << msg;
    throw ParseError(oss.str());
  }

  void skip_ws() {
    while (!eof() && std::isspace(static_cast<unsigned char>(peek()))) i++;
  }

  void consume(const char* literal) {
    for (const char* p = literal; *p; ++p) {
      if (eof() || get() != *p) error(std::string("Expected '") + literal + "'");
    }
  }

  Value parse_null() {
    consume("null");
    return Value(Null{});
  }

  Value parse_bool() {
    if (peek() == 't') { consume("true"); return Value(true); }
    consume("false");
    return Value(false);
  }

  double parse_number() {
    // -? (0 | [1-9][0-9]*) (.[0-9]+)? ([eE][+-]?[0-9]+)?
    size_t start = i;

    if (peek() == '-') get();

    if (eof()) error("Invalid number");
    if (peek() == '0') {
      get();
    } else {
      if (!std::isdigit(static_cast<unsigned char>(peek()))) error("Invalid number");
      while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) get();
    }

    if (!eof() && peek() == '.') {
      get();
      if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) error("Invalid fraction");
      while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) get();
    }

    if (!eof() && (peek() == 'e' || peek() == 'E')) {
      get();
      if (!eof() && (peek() == '+' || peek() == '-')) get();
      if (eof() || !std::isdigit(static_cast<unsigned char>(peek()))) error("Invalid exponent");
      while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) get();
    }

    std::string num = src.substr(start, i - start);
    try {
      size_t used = 0;
      double val = std::stod(num, &used);
      if (used != num.size()) error("Invalid number format");
      return val;
    } catch (...) {
      error("Invalid number");
    }
  }

  static int hex_val(char c) {
    if ('0' <= c && c <= '9') return c - '0';
    if ('a' <= c && c <= 'f') return 10 + (c - 'a');
    if ('A' <= c && c <= 'F') return 10 + (c - 'A');
    return -1;
  }

  static void append_utf8(std::string& out, uint32_t codepoint) {
    if (codepoint <= 0x7F) {
      out.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
      out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
      out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
      out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
      out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
      out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
      out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
  }

  std::string parse_string() {
    if (get() != '"') error("Expected '\"' to start string");

    std::string out;
    while (!eof()) {
      char c = get();
      if (c == '"') return out;
      if (static_cast<unsigned char>(c) < 0x20) error("Control character in string");

      if (c != '\\') {
        out.push_back(c);
        continue;
      }

      if (eof()) error("Invalid escape sequence");
      char e = get();
      switch (e) {
        case '"': out.push_back('"'); break;
        case '\\': out.push_back('\\'); break;
        case '/': out.push_back('/'); break;
        case 'b': out.push_back('\b'); break;
        case 'f': out.push_back('\f'); break;
        case 'n': out.push_back('\n'); break;
        case 'r': out.push_back('\r'); break;
        case 't': out.push_back('\t'); break;
        case 'u': {
          if (i + 4 > src.size()) error("Invalid \\u escape");
          uint32_t cp = 0;
          for (int k = 0; k < 4; k++) {
            int hv = hex_val(src[i++]);
            if (hv < 0) error("Invalid hex in \\u escape");
            cp = (cp << 4) | static_cast<uint32_t>(hv);
          }
          append_utf8(out, cp);
          break;
        }
        default:
          error("Unknown escape sequence");
      }
    }
    error("Unterminated string");
  }

  Array parse_array() {
    if (get() != '[') error("Expected '['");
    skip_ws();

    Array arr;
    if (!eof() && peek() == ']') { get(); return arr; }

    while (true) {
      arr.push_back(parse_value());
      skip_ws();

      if (eof()) error("Unterminated array");
      char c = get();
      if (c == ']') break;
      if (c != ',') error("Expected ',' or ']'");
      skip_ws();
    }
    return arr;
  }

  Object parse_object() {
    if (get() != '{') error("Expected '{'");
    skip_ws();

    Object obj;
    if (!eof() && peek() == '}') { get(); return obj; }

    while (true) {
      skip_ws();
      if (eof() || peek() != '"') error("Expected string key");
      std::string key = parse_string();

      skip_ws();
      if (eof() || get() != ':') error("Expected ':' after key");
      skip_ws();

      obj.emplace(std::move(key), parse_value());
      skip_ws();

      if (eof()) error("Unterminated object");
      char c = get();
      if (c == '}') break;
      if (c != ',') error("Expected ',' or '}'");
      skip_ws();
    }
    return obj;
  }
};

Value parse(const std::string& input) {
  Parser p(input);
  Value v = p.parse_value();
  p.expect_end();
  return v;
}

// ----------------- stringify (debug-friendly) -----------------

static void stringify_impl(std::ostringstream& oss, const Value& v);

static void stringify_string(std::ostringstream& oss, const std::string& s) {
  oss << '"';
  for (char c : s) {
    switch (c) {
      case '"': oss << "\\\""; break;
      case '\\': oss << "\\\\"; break;
      case '\b': oss << "\\b"; break;
      case '\f': oss << "\\f"; break;
      case '\n': oss << "\\n"; break;
      case '\r': oss << "\\r"; break;
      case '\t': oss << "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) < 0x20) {
          oss << "\\u" << std::hex << std::setw(4) << std::setfill('0')
              << (int)(unsigned char)c << std::dec;
        } else {
          oss << c;
        }
    }
  }
  oss << '"';
}

static void stringify_impl(std::ostringstream& oss, const Value& v) {
  const auto& d = v.data;

  if (std::holds_alternative<Null>(d)) { oss << "null"; return; }
  if (auto b = std::get_if<Bool>(&d)) { oss << (*b ? "true" : "false"); return; }
  if (auto n = std::get_if<Number>(&d)) { oss << *n; return; }
  if (auto s = std::get_if<String>(&d)) { stringify_string(oss, *s); return; }

  if (auto a = std::get_if<Array>(&d)) {
    oss << '[';
    for (size_t k = 0; k < a->size(); k++) {
      if (k) oss << ',';
      stringify_impl(oss, (*a)[k]);
    }
    oss << ']';
    return;
  }

  if (auto o = std::get_if<Object>(&d)) {
    oss << '{';
    bool first = true;
    for (const auto& kv : *o) {
      if (!first) oss << ',';
      first = false;
      stringify_string(oss, kv.first);
      oss << ':';
      stringify_impl(oss, kv.second);
    }
    oss << '}';
    return;
  }
}

std::string stringify(const Value& v) {
  std::ostringstream oss;
  stringify_impl(oss, v);
  return oss.str();
}
static void indent_n(std::ostringstream& oss, int n) {
  for (int i = 0; i < n; i++) oss << ' ';
}

static void stringify_pretty_impl(std::ostringstream& oss, const Value& v, int indent, int depth) {
  const auto& d = v.data;

  if (std::holds_alternative<Null>(d)) { oss << "null"; return; }
  if (auto b = std::get_if<Bool>(&d)) { oss << (*b ? "true" : "false"); return; }
  if (auto n = std::get_if<Number>(&d)) { oss << *n; return; }
  if (auto s = std::get_if<String>(&d)) { stringify_string(oss, *s); return; }

  if (auto a = std::get_if<Array>(&d)) {
    if (a->empty()) { oss << "[]"; return; }
    oss << "[\n";
    for (size_t k = 0; k < a->size(); k++) {
      indent_n(oss, (depth + 1) * indent);
      stringify_pretty_impl(oss, (*a)[k], indent, depth + 1);
      if (k + 1 < a->size()) oss << ",";
      oss << "\n";
    }
    indent_n(oss, depth * indent);
    oss << "]";
    return;
  }

  if (auto o = std::get_if<Object>(&d)) {
    if (o->empty()) { oss << "{}"; return; }
    oss << "{\n";

    size_t count = 0;
    for (const auto& kv : *o) {   // works for std::map
      indent_n(oss, (depth + 1) * indent);
      stringify_string(oss, kv.first);
      oss << ": ";
      stringify_pretty_impl(oss, kv.second, indent, depth + 1);
      if (++count < o->size()) oss << ",";
      oss << "\n";
    }

    indent_n(oss, depth * indent);
    oss << "}";
    return;
  }
}

std::string stringify_pretty(const Value& v, int indent) {
  if (indent < 0) indent = 0;
  std::ostringstream oss;
  stringify_pretty_impl(oss, v, indent, 0);
  return oss.str();
}

} // namespace json
