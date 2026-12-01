#include "client_network.h"

#include <string>
#include <utility>

ClientNetwork::ClientNetwork(const char* hostname, const char* servername):
        protocol(std::move(Socket(hostname, servername))),
        send_queue(),
        receive_queue(),
        inventory_queue(),
        multiplayer_queue(),
        chat_queue(),
        events_queue(),
        chest_queue(),
        sender(send_queue, protocol),
        receiver(receive_queue, inventory_queue, multiplayer_queue, chat_queue, events_queue,
                 community_queue, chest_queue, protocol) {}

void ClientNetwork::start() {
    sender.start();
    receiver.start();
    started = true;
}

void ClientNetwork::stop() {
    if (!started) {
        return;
    }
    started = false;

    send_queue.close();
    receive_queue.close();
    inventory_queue.close();
    multiplayer_queue.close();
    chat_queue.close();
    events_queue.close();
    community_queue.close();
    chest_queue.close();
    protocol.close();

    sender.stop();
    receiver.stop();

    sender.join();
    receiver.join();
}

WorldList ClientNetwork::list_worlds() {
    protocol.send_list_worlds();
    ServerEventType type = protocol.receive_event_type();
    if (type != ServerEventType::WORLD_LIST) {
        throw std::runtime_error("Se esperaba WORLD_LIST del servidor al listar mundos");
    }
    return protocol.receive_world_list();
}

GameList ClientNetwork::list_games(const std::string& username) {
    protocol.send_list_games(username);
    ServerEventType type = protocol.receive_event_type();
    if (type != ServerEventType::GAME_LIST) {
        throw std::runtime_error("Se esperaba GAME_LIST del servidor al listar partidas");
    }
    return protocol.receive_game_list();
}

JoinResponse ClientNetwork::create_game(const CreateGame& command) {
    protocol.send_create_game(command);
    ServerEventType type = protocol.receive_event_type();
    if (type != ServerEventType::JOIN_RESPONSE) {
        throw std::runtime_error("Se esperaba JOIN_RESPONSE del servidor al crear partida");
    }
    return protocol.receive_join_response();
}

JoinResponse ClientNetwork::join_game(const JoinGame& command) {
    protocol.send_join_game(command);
    ServerEventType type = protocol.receive_event_type();
    if (type != ServerEventType::JOIN_RESPONSE) {
        throw std::runtime_error("Se esperaba JOIN_RESPONSE del servidor al unirse a la partida");
    }
    return protocol.receive_join_response();
}

void ClientNetwork::send_command_move(const MoveInput& command) { send_queue.push(command); }

void ClientNetwork::send_action(const Action& action) { send_queue.push(action); }

void ClientNetwork::enable_multiplayer() { send_queue.push(EnableMultiplayer{}); }

bool ClientNetwork::try_pop_game_state(WorldSnapshot& state) {
    return receive_queue.try_pop(state);
}

bool ClientNetwork::try_pop_inventory(Inventory& inventory) {
    return inventory_queue.try_pop(inventory);
}

bool ClientNetwork::try_pop_multiplayer_status(MultiplayerStatus& status) {
    return multiplayer_queue.try_pop(status);
}

void ClientNetwork::send_chat(const ChatMessage& message) { send_queue.push(message); }

bool ClientNetwork::try_pop_chat(ChatMessage& message) { return chat_queue.try_pop(message); }

bool ClientNetwork::try_pop_game_events(GameEvents& events) { return events_queue.try_pop(events); }

void ClientNetwork::send_cheat(const Cheat& cheat) { send_queue.push(cheat); }

bool ClientNetwork::try_pop_community_status(CommunityCenterStatus& status) {
    return community_queue.try_pop(status);
}

bool ClientNetwork::try_pop_chest_contents(ChestContents& contents) {
    return chest_queue.try_pop(contents);
}

bool ClientNetwork::is_connected() const { return receiver.is_alive(); }

void ClientNetwork::send_end_day_ok() { send_queue.push(EndDayOk{}); }

ClientNetwork::~ClientNetwork() { stop(); }
