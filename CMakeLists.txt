cmake_minimum_required(VERSION 3.16)
project(json_parser LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(jsonlib src/json.cpp)
target_include_directories(jsonlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(json_parser src/main.cpp)
target_link_libraries(json_parser PRIVATE jsonlib)

add_executable(json_tests tests/test.cpp)
target_link_libraries(json_tests PRIVATE jsonlib)