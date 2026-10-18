#include <gtest/gtest.h>

#include <thread>

#include "client_protocol.h"
#include "server.h"

// El cliente manda MOVE_INPUT y el ervidor (game loop placeholder) responde WORLD_SNAPSHOT.
TEST(ServerIntegrationTest, MoveInputRoundTripReturnsWorldSnapshot) {
    const char* port = "47999";

    ServerApp server(port);
    std::thread server_thread([&server]() {
        server.start();
        server.join();
    });

    ClientProtocol client(Socket("127.0.0.1", port));

    MoveInput move{.dir_x = 1.0f, .dir_y = 0.0f};
    client.send_move_input(move);

    ASSERT_EQ(client.receive_event_type(), ServerEventType::WORLD_SNAPSHOT);
    WorldSnapshot snapshot = client.receive_world_snapshot();
    EXPECT_GE(snapshot.current_tick, 1u);

    server.stop();
    server_thread.join();
}
