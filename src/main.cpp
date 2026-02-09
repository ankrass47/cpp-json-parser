#include "json.hpp"
#include <iostream>
#include <fstream>
#include <sstream>

static std::string read_all(std::istream& in) {
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

int main(int argc, char** argv) {
  try {
    std::string input;

    if (argc >= 2) {
      std::ifstream f(argv[1]);
      if (!f) {
        std::cerr << "Could not open file: " << argv[1] << "\n";
        return 1;
      }
      input = read_all(f);
    } else {
      input = read_all(std::cin);
    }

    json::Value v = json::parse(input);
    std::cout << json::stringify(v) << "\n";
    return 0;
  } catch (const json::ParseError& e) {
    std::cerr << e.what() << "\n";
    return 2;
  }
}
