cmake_minimum_required(VERSION 3.19)
project(cpp-tree-sitter)

set(PACKAGE_NAME cpp-tree-sitter)
set(PACKAGE_VERSION 0.0.3)
set(PACKAGE_STRING "${PACKAGE_NAME} ${PACKAGE_VERSION}")
set(PACKAGE_BUGREPORT "wsumner@sfu.ca")

add_compile_options(
  "$<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra;-Wconversion>"
)


include(external/cpp-tree-sitter/cmake/CPM.cmake)

# We want to automatically download and provide tree-sitter to users of
# the package, so pull it in and retrofit cmake dependencies on top of it.
CPMAddPackage(
  NAME tree-sitter
  GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter.git
  VERSION 0.22.6
  DOWNLOAD_ONLY YES
)

if (tree-sitter_ADDED)
  add_library(tree-sitter)
  target_sources(tree-sitter PRIVATE
    "${tree-sitter_SOURCE_DIR}/lib/src/lib.c"
  )
  target_include_directories(tree-sitter
    PRIVATE
      $<BUILD_INTERFACE:${tree-sitter_SOURCE_DIR}/lib/src>
    PUBLIC
      $<INSTALL_INTERFACE:include>
      $<BUILD_INTERFACE:${tree-sitter_SOURCE_DIR}/lib/include>
  )
  target_compile_options(tree-sitter PRIVATE
    "$<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wno-conversion>"
  )
endif()

CPMAddPackage(
  NAME cpp-tree-sitter
  GIT_REPOSITORY https://github.com/nsumner/cpp-tree-sitter.git
  GIT_TAG v0.0.3
)



add_library(tree-sitter-socialgaming)
target_sources(tree-sitter-socialgaming PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src/parser.c
)

target_link_libraries(tree-sitter-socialgaming PUBLIC tree-sitter)
target_include_directories(tree-sitter-socialgaming
  PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)


add_executable(main 
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/extract_objs/ExtractConfiguration.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/extract_objs/ExtractConstants.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/utils/TreePrinterToPDF.cpp
)

target_link_libraries(main PRIVATE cpp-tree-sitter tree-sitter-socialgaming)
target_include_directories(main PRIVATE 
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/include/extract_objs
  ${CMAKE_CURRENT_SOURCE_DIR}/include/game_objs
  ${CMAKE_CURRENT_SOURCE_DIR}/include/utils
)
set_property(TARGET main PROPERTY CXX_STANDARD 20)