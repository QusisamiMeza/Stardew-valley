#include "sender.h"

#include <exception>
#include <iostream>
#include <variant>

Sender::Sender(ServerProtocol& protocol, Queue<ServerMessage>& output_queue):
        protocol(protocol), output_queue(output_queue) {}

void Sender::run() {
    while (should_keep_running()) {
        try {
            ServerMessage message = output_queue.pop();
            std::visit([this](const auto& payload) { send_payload(payload); }, message);
        } catch (const ClosedQueue&) {
            break;
        } catch (const std::exception& err) {
            std::cerr << "Sender: error inesperado enviando mensaje: " << err.what() << "\n";
            break;
        }
    }
}

void Sender::send_payload(const WorldSnapshot& snapshot) { protocol.send_world_snapshot(snapshot); }

void Sender::send_payload(const JoinResponse& response) { protocol.send_join_response(response); }

void Sender::send_payload(const Inventory& inventory) { protocol.send_inventory(inventory); }

void Sender::send_payload(const GameEvents& events) { protocol.send_game_events(events); }

void Sender::send_payload(const ChestContents& contents) { protocol.send_chest_contents(contents); }

void Sender::send_payload(const ChatMessage& message) { protocol.send_chat_message(message); }

void Sender::send_payload(const WorldList& payload) { protocol.send_world_list(payload); }

void Sender::send_payload(const GameList& payload) { protocol.send_game_list(payload); }

void Sender::send_payload(const MultiplayerStatus& status) {
    protocol.send_multiplayer_status(status);
}

void Sender::send_payload(const CommunityCenterStatus& status) {
    protocol.send_community_center_status(status);
}
