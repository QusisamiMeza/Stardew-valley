include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(COMMON_SOURCES
    ${CMAKE_SOURCE_DIR}/common/liberror.cpp
    ${CMAKE_SOURCE_DIR}/common/resolver.cpp
    ${CMAKE_SOURCE_DIR}/common/resolvererror.cpp
    ${CMAKE_SOURCE_DIR}/common/socket.cpp
    ${CMAKE_SOURCE_DIR}/common/protocol/protocol.cpp
    ${CMAKE_SOURCE_DIR}/common/protocol/client_protocol.cpp
    ${CMAKE_SOURCE_DIR}/common/protocol/server_protocol.cpp
)

add_executable(run_tests
    protocol_test.cpp
    ${COMMON_SOURCES}
)

target_include_directories(run_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/common/protocol
)

target_link_libraries(run_tests PRIVATE
    gtest_main
    pthread
)

add_test(NAME AllProtocolTests COMMAND run_tests)