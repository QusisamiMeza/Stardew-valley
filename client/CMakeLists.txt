add_executable(client
      src/main.cpp
      src/client_app.cpp
      src/network/client_network.cpp
      src/network/receiver.cpp
      src/network/sender.cpp
  )
  target_link_libraries(client PRIVATE stardew_common pthread)