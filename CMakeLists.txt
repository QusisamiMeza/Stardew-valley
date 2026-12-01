cmake_minimum_required(VERSION 3.14)
project(StardewNetworking CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Opción para activar o desactivar la compilación de tests
option(BUILD_TESTS "Build test suite" ON)
option(BUILD_GAME "Enable / disable game program." ON)
option(BUILD_EDITOR "Enable / disable editor program." ON)

# Rutas que leen los binarios. Por defecto apuntan al árbol de fuentes (desarrollo);
# install.sh las redirige a ~/.local/share/stardew-valley y ~/.config/stardew-valley.
set(STARDEW_ASSETS_DIR "${CMAKE_SOURCE_DIR}/assets" CACHE PATH "Directorio de assets")
set(STARDEW_CONFIG_DIR "${CMAKE_SOURCE_DIR}/assets/config" CACHE PATH "Directorio de configuración")

# Dependencias de terceros (toml++, ...)
include(cmake/tomlplusplus.cmake)

# Incluir subdirectorios del código fuente
add_subdirectory(common)

if(BUILD_GAME)
    add_subdirectory(client)
    add_subdirectory(server)
endif()

# Solo entra a la carpeta tests si la opción está encendida
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(BUILD_EDITOR)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    add_executable(stardew_editor)
    add_subdirectory(editor)
endif()

# Assets (imágenes, audio, mapas, collision.toml) a <prefix>/share/stardew-valley;
# los archivos de configuración del juego van aparte, a STARDEW_CONFIG_DIR.
install(DIRECTORY assets/ DESTINATION share/stardew-valley
        COMPONENT assets
        PATTERN "default_config.toml" EXCLUDE
        PATTERN "game_data.toml" EXCLUDE)
install(FILES assets/config/default_config.toml assets/config/game_data.toml DESTINATION ${STARDEW_CONFIG_DIR} COMPONENT config)