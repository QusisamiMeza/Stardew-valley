add_library(stardew_common STATIC
    liberror.cpp
    resolver.cpp
    resolvererror.cpp
    socket.cpp
    map/map.cpp
    map/map_parser.cpp
    map/map_validator.cpp
    protocol/protocol.cpp
    protocol/client_protocol.cpp
    protocol/server_protocol.cpp
)

target_include_directories(stardew_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol
)

target_link_libraries(stardew_common PUBLIC pthread tomlplusplus::tomlplusplus)
