cmake_minimum_required(VERSION 3.24)
project(engine_logic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOCIALGAMING_AST_ROOT "${CMAKE_SOURCE_DIR}/../tree-sitter-socialgaming/src")
include_directories(${SOCIALGAMING_AST_ROOT}/game_objs)


add_subdirectory(configurator)
add_subdirectory(engine)
add_subdirectory(validator)


add_executable(engineDemoTest engineDemoTest.cpp)
target_link_libraries(engineDemoTest PRIVATE configurator engine validator)