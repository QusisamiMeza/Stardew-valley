include(FetchContent)

# libSDL2pp: wrapper C++ (RAII + excepciones) sobre SDL2
set(SDL2PP_WITH_IMAGE ON)
set(SDL2PP_WITH_TTF ON)
set(SDL2PP_WITH_MIXER ON)
set(SDL2PP_WITH_EXAMPLES OFF)
set(SDL2PP_WITH_TESTS OFF)
set(SDL2PP_STATIC ON)

FetchContent_Declare(
  libSDL2pp
  GIT_REPOSITORY https://github.com/libSDL2pp/libSDL2pp.git
  GIT_TAG 0.18.1
)
FetchContent_MakeAvailable(libSDL2pp)

# Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_executable(client
      src/main.cpp
      src/client_app.cpp
      src/game/local_player.cpp
      src/network/client_network.cpp
      src/network/receiver.cpp
      src/network/sender.cpp
      src/game/render/game_renderer.cpp
      src/game/sprites/player_sprite.cpp
      src/connection/connection.cpp
      src/connection/connectionwindow.cpp
      src/launcher/launcher.cpp
      src/launcher/mainwindow.cpp
      src/launcher/loginscreen.cpp
      src/launcher/startscreen.cpp
      src/launcher/creategamescreen.cpp
      src/launcher/joingamescreen.cpp
      src/launcher/loadgamescreen.cpp
      src/launcher/characterscreen.cpp
      assets/launcher/resources.qrc
      src/game/render/map_renderer.cpp
      src/game/render/crop_renderer.cpp
      src/game/render/mineral_renderer.cpp
      src/game/render/object_renderer.cpp
      src/game/render/camera.cpp
      src/game/sprites/texture_manager.cpp
      src/game/sprites/sprite_catalog.cpp
      src/game/sprites/animator.cpp
      src/game/sprites/animation.cpp
      src/game/sprites/sheet.cpp
      src/game/render/inventory_bar.cpp
      src/game/render/text_renderer.cpp
      src/game/input/input_router.cpp
      src/game/input/sdl_event.cpp
      src/game/input/action_factory.cpp
      src/game/input/interact_input.cpp
      src/game/input/movement_input.cpp
      src/game/input/slot_input.cpp
      src/game/input/world_input.cpp
      src/game/chat/chat_box.cpp
      src/game/input/chat_input.cpp
      src/game/chat/chat_parser.cpp
      src/game/hud/stat_bar.cpp
      src/game/hud/hud.cpp
      src/game/render/animal_renderer.cpp
      src/game/sprites/animal_sprite.cpp
      src/game/hud/clock_hud.cpp
      src/game/hud/money_hud.cpp
      src/game/settings/settings_menu.cpp
      src/game/input/settings_input.cpp
      src/game/chat/cheat_parser.cpp
      src/game/audio/music_player.cpp
      src/game/audio/audio_manager.cpp
      src/game/audio/sound_manager.cpp
      src/game/audio/sound_catalog.cpp
      src/launcher/farmerportrait.cpp
      src/game/sprites/enemy_sprite.cpp
      src/game/sprites/trap_sprite.cpp
      src/game/render/enemy_renderer.cpp
      src/game/render/trap_renderer.cpp
      src/game/render/projectile_renderer.cpp
      src/game/render/day_night_overlay.cpp
      src/game/input/bundle_input.cpp
      src/game/render/nine_slice.cpp
      src/game/community_center/bundle_panel.cpp
      src/game/community_center/donation_commands.cpp
      src/game/render/close_button.cpp
      src/game/input/gift_input.cpp
      src/game/gift/gift_prompt.cpp
      src/game/input/slot_picker.cpp
      src/game/render/victory_screen.cpp
      src/game/input/victory_input.cpp
      src/game/render/dark_overlay.cpp
      src/game/render/menu_button.cpp
      src/game/render/day_end_screen.cpp
      src/game/input/day_end_input.cpp
      src/game/render/name_tag_painter.cpp
      src/game/world_map/world_map_panel.cpp
      src/game/input/world_map_input.cpp
      src/game/render/slot_painter.cpp
      src/game/chest/chest_panel.cpp
      src/game/input/chest_input.cpp
      src/game/world_map/world_map_data.cpp
      src/game/world_map/map_player_painter.cpp
      src/game/world_map/map_landmark_painter.cpp
      src/game/render/death_screen.cpp
      src/launcher/launchermusic.cpp
      src/launcher/app_fonts.cpp
  )
target_link_libraries(client PRIVATE stardew_common pthread SDL2pp::SDL2pp Qt6::Widgets Qt6::Multimedia)

target_compile_definitions(client PRIVATE ASSETS_PATH="${STARDEW_ASSETS_DIR}" MAPS_PATH="${STARDEW_ASSETS_DIR}/maps" QT_NO_KEYWORDS)

install(PROGRAMS $<TARGET_FILE:client> DESTINATION bin RENAME stardew-valley-client COMPONENT binaries)
