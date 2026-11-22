# Modelo de mapas (tiles, zonas, entidades), parser, validador y escritor de
# archivos .toml. Es una libreria aparte para que el editor pueda linkear
# solo el modelo de mapas, sin sockets ni protocolo.
add_library(common_map STATIC
    map/map.cpp
    map/zone.cpp
    map/tile.cpp
    map/entity_spawn.cpp
    map/map_parser.cpp
    map/map_validator.cpp
    map/map_writer.cpp
    map/trap_rules.cpp
)

target_include_directories(common_map PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(common_map PUBLIC tomlplusplus::tomlplusplus)

add_library(stardew_common STATIC
    liberror.cpp
    resolver.cpp
    resolvererror.cpp
    socket.cpp
    protocol/protocol.cpp
    protocol/client_protocol.cpp
    protocol/server_protocol.cpp
)

target_include_directories(stardew_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol
)

target_link_libraries(stardew_common PUBLIC common_map pthread tomlplusplus::tomlplusplus)
