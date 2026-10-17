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
    server_test.cpp
    server_flow_test.cpp
)

target_include_directories(run_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/common/protocol
)

target_link_libraries(run_tests PRIVATE
    gtest_main
    stardew_common
    server_core
    pthread
)

add_test(NAME AllProtocolTests COMMAND run_tests)
