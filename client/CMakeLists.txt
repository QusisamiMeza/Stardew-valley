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
find_package(Qt6 REQUIRED COMPONENTS Widgets)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_executable(client
      src/main.cpp
      src/client_app.cpp
      src/network/client_identity.cpp
      src/network/client_network.cpp
      src/network/receiver.cpp
      src/network/sender.cpp
      src/game/game_renderer.cpp
      src/game/player_sprite.cpp
      src/launcher/launcher.cpp
      src/launcher/mainwindow.cpp
      src/launcher/startscreen.cpp
      src/launcher/creategamescreen.cpp
      src/launcher/joingamescreen.cpp
      src/launcher/loadgamescreen.cpp
      src/launcher/characterscreen.cpp
      assets/launcher/resources.qrc
      src/game/map_renderer.cpp
      src/game/crop_renderer.cpp
      src/game/camera.cpp
      src/game/texture_manager.cpp
      src/game/sprite_catalog.cpp
      src/game/animator.cpp
      src/game/animation.cpp
      src/game/sheet.cpp
      src/game/inventory_bar.cpp
      src/game/text_renderer.cpp
      src/game/input_router.cpp
      src/game/movement_input.cpp
      src/game/slot_input.cpp
      src/game/world_input.cpp
      src/game/chat_box.cpp
      src/game/chat_input.cpp
      src/game/chat_parser.cpp
      src/game/npc_input.cpp
  )
target_link_libraries(client PRIVATE stardew_common pthread SDL2pp::SDL2pp Qt6::Widgets)

target_compile_definitions(client PRIVATE ASSETS_PATH="${CMAKE_SOURCE_DIR}/assets" MAPS_PATH="${CMAKE_SOURCE_DIR}/assets/maps" QT_NO_KEYWORDS)

