file(GLOB CONFIGURATOR_SRC "src/*.cpp" "include/*.h")
add_library(configurator ${CONFIGURATOR_SRC})
target_include_directories(configurator PUBLIC include)