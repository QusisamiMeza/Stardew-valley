include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(run_tests
    protocol_test.cpp
)

target_include_directories(run_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/common/protocol
)

<<<<<<< HEAD
# Los tests de mapa cargan los .toml de ejemplo por ruta absoluta, asi no
# dependen del directorio desde el que se corrigen.
target_compile_definitions(run_tests PRIVATE
    TEST_MAPS_DIR="${CMAKE_SOURCE_DIR}/assets/maps"
    TEST_CONFIG_DIR="${CMAKE_SOURCE_DIR}/assets/config"
)

=======
>>>>>>> develop
target_link_libraries(run_tests PRIVATE
    gtest_main
    stardew_common
    pthread
)

add_test(NAME AllProtocolTests COMMAND run_tests)
