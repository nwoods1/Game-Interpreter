file(GLOB ENGINE_SRC "src/*.cpp" "include/*.h")
add_library(engine ${ENGINE_SRC})
target_include_directories(engine PUBLIC include)