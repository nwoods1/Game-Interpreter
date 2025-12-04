add_library(lobby
  src/Lobby.cpp
  src/Player.cpp
  src/LobbyManager.cpp
  src/Messenger.cpp
)
target_include_directories(lobby PUBLIC include)
target_link_libraries(lobby networking)

# --- Testing ---#
enable_testing()
add_executable(LobbyTests
    test/LobbyTests.cpp
)

target_link_libraries(LobbyTests
    lobby
    networking
)

target_include_directories(LobbyTests PRIVATE
    ${CMAKE_SOURCE_DIR}/external/doctest
    ${CMAKE_SOURCE_DIR}/lib/lobby/include
    ${CMAKE_SOURCE_DIR}/lib/networking/include
)

add_test(NAME LobbyTests COMMAND LobbyTests)