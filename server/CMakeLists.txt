add_library(server_core STATIC
    acceptor.cpp
    matches_monitor.cpp
    server.cpp
    client_handler/client_handler.cpp
    client_handler/receiver.cpp
    client_handler/sender.cpp
    game/game_loop.cpp
    game/match.cpp
    game/player.cpp
    game/world.cpp
)

target_include_directories(server_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(server_core PUBLIC stardew_common pthread)

add_executable(server main.cpp)
target_link_libraries(server PRIVATE server_core)
