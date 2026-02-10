#include "json.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <cstdlib>

static std::string read_all(std::istream& in) {
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

int main(int argc, char** argv) {
  try {
    bool pretty = false;
    int indent = 2;
    const char* filename = nullptr;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
      if (std::strcmp(argv[i], "--pretty") == 0) {
        pretty = true;
      }
      else if (std::strcmp(argv[i], "--indent") == 0 && i + 1 < argc) {
        indent = std::atoi(argv[++i]);
      }
      else {
        // If argument doesn't start with '-', treat as filename
        if (argv[i][0] != '-') {
          filename = argv[i];
        }
      }
    }

    std::string input;

    if (filename) {
      std::ifstream f(filename);
      if (!f) {
        std::cerr << "Could not open file: " << filename << "\n";
        return 1;
      }
      input = read_all(f);
    } else {
      input = read_all(std::cin);
    }

    json::Value v = json::parse(input);

    if (pretty) {
      std::cout << json::stringify_pretty(v, indent) << "\n";
    } else {
      std::cout << json::stringify(v) << "\n";
    }

    return 0;
  }
  catch (const json::ParseError& e) {
    std::cerr << e.what() << "\n";
    return 2;
  }
}
