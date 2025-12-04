file(GLOB VALIDATOR_SRC "src/*.cpp" "include/*.h")
add_library(validator ${VALIDATOR_SRC})
target_include_directories(validator PUBLIC include)