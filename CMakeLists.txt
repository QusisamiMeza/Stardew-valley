cmake_minimum_required(VERSION 3.14)
project(StardewNetworking CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Opción para activar o desactivar la compilación de tests
option(BUILD_TESTS "Build test suite" ON)

# Dependencias de terceros (toml++, ...)
include(cmake/tomlplusplus.cmake)

# Incluir subdirectorios del código fuente
add_subdirectory(common)
add_subdirectory(client)
add_subdirectory(server)

# Solo entra a la carpeta tests si la opción está encendida
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()