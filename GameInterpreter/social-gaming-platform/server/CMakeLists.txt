
add_executable(game_server
  chatserver.cpp
)

set_target_properties(game_server
                      PROPERTIES
                      LINKER_LANGUAGE CXX
                      CXX_STANDARD 17
                      PREFIX ""
)

find_package(Threads REQUIRED)

target_link_libraries(game_server
  lobby
  ${CMAKE_THREAD_LIBS_INIT}
)

install(TARGETS game_server
  RUNTIME DESTINATION bin
)

