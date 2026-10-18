#include "client_network.h"
#include <utility>

ClientNetwork::ClientNetwork(const char* hostname, const char* servername)
    : protocol(std::move(Socket(hostname, servername))),
      send_queue(),
      receive_queue(),
      sender(send_queue, protocol),
      receiver(receive_queue, protocol) {
}

void ClientNetwork::start() {
    sender.start();
    receiver.start();
}

void ClientNetwork::stop() {

    send_queue.close();
    receive_queue.close();
    protocol.close();

    sender.stop();
    receiver.stop();

    sender.join();
    receiver.join();
}

void ClientNetwork::send_command_move(const MoveInput& command) {
    send_queue.push(command);
}

bool ClientNetwork::try_pop_game_state(WorldSnapshot& state) {
    return receive_queue.try_pop(state);
}