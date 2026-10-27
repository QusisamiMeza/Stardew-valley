cmake_minimum_required(VERSION 3.14)
project(StardewNetworking CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Opción para activar o desactivar la compilación de tests
option(BUILD_TESTS "Build test suite" OFF)
option(BUILD_GAME "Enable / disable game program." OFF)
option(BUILD_EDITOR "Enable / disable editor program." ON)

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