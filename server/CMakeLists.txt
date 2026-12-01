add_library(server_core STATIC
    src/acceptor.cpp
    src/invite_code_generator.cpp
    src/lobby_manager.cpp
    src/map_registry.cpp
    src/matches_monitor.cpp
    src/server.cpp
    src/users_monitor.cpp
    src/client_handler/client_handler.cpp
    src/client_handler/command_router.cpp
    src/client_handler/receiver.cpp
    src/client_handler/sender.cpp
    src/config/game_config_parser.cpp
    src/config/game_data_parser.cpp
    src/config/toml_reader.cpp
    src/game/cheat_manager.cpp
    src/game/clients_monitor.cpp
    src/game/day_end_vote.cpp
    src/game/game_clock.cpp
    src/game/game_event_log.cpp
    src/game/game_loop.cpp
    src/game/dungeon/enemy/enemy.cpp
    src/game/dungeon/enemy/orc.cpp
    src/game/dungeon/enemy/skeleton.cpp
    src/game/dungeon/enemy/skull.cpp
    src/game/dungeon/enemy/vampire.cpp
    src/game/dungeon/dungeon.cpp
    src/game/dungeon/mineral_manager.cpp
    src/game/dungeon/enemy_manager.cpp
    src/game/dungeon/player_damage_manager.cpp
    src/game/dungeon/projectile_manager.cpp
    src/game/dungeon/trap_manager.cpp
    src/game/dungeon/room.cpp
    src/game/dungeon/mineral_catalog.cpp
    src/game/dungeon/mineral_rock.cpp
    src/game/farm/animal.cpp
    src/game/farm/animal_catalog.cpp
    src/game/farm/crop_catalog.cpp
    src/game/farm/animal_system.cpp
    src/game/farm/farm.cpp
    src/game/farm/crop.cpp
    src/game/farm/soil_tile.cpp
    src/game/farm/quality.cpp
    src/game/farm/farming_system.cpp
    src/game/farm/chest_system.cpp
    src/game/farm/bed.cpp
    src/game/farm/bed_system.cpp
    src/game/farm/furniture.cpp
    src/game/farm/furniture_system.cpp
    src/game/housing/player_wake_service.cpp
    src/game/interaction/npc_interaction_service.cpp
    src/game/match.cpp
    src/game/movement_system.cpp
    src/game/player.cpp
    src/game/player_registry.cpp
    src/game/player_spawn_service.cpp
    src/game/portal_manager.cpp
    src/game/utils/interaction.cpp
    src/game/utils/item_container.cpp
    src/game/utils/vitality.cpp
    src/game/world.cpp
    src/game/social/chat_manager.cpp
    src/game/social/gift_manager.cpp
    src/game/victory/victory_manager.cpp
    src/game/town/market_pricing.cpp
    src/game/town/town.cpp
    src/game/town/bundle.cpp
    src/game/town/community_center.cpp
    src/game/town/community_center_command.cpp
    src/game/town/community_center_status_mapper.cpp
    src/game/town/community_room.cpp
    src/game/town/donation_service.cpp
    src/game/tools/tool_catalog.cpp
    src/game/town/merchant/merchant.cpp
    src/game/town/merchant/clint.cpp
    src/game/town/merchant/marnie.cpp
    src/game/town/merchant/pierre.cpp
    src/game/town/merchant/robin.cpp
    src/persistence/game_save.cpp
    src/persistence/match_persistence_manager.cpp
    src/persistence/save_repository.cpp
    src/persistence/save_serializer.cpp
)

target_include_directories(server_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(server_core PUBLIC stardew_common pthread)

add_executable(server src/main.cpp)
target_link_libraries(server PRIVATE server_core)
target_compile_definitions(server PRIVATE
    DEFAULT_MAPS_DIR="${STARDEW_ASSETS_DIR}/maps"
    DEFAULT_CONFIG_PATH="${STARDEW_CONFIG_DIR}/default_config.toml"
    DEFAULT_DATA_PATH="${STARDEW_CONFIG_DIR}/game_data.toml")

install(PROGRAMS $<TARGET_FILE:server> DESTINATION bin RENAME stardew-valley-server COMPONENT binaries)
