add_executable(client
      main.cpp
      client_app.cpp
      network/client_network.cpp
      network/receiver.cpp
      network/sender.cpp
  )
  target_link_libraries(client PRIVATE stardew_common pthread)