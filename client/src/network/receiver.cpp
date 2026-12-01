#include "receiver.h"

ReceiverThread::ReceiverThread(Queue<WorldSnapshot>& receive_queue,
                               Queue<Inventory>& inventory_queue,
                               Queue<MultiplayerStatus>& multiplayer_queue,
                               Queue<ChatMessage>& chat_queue, Queue<GameEvents>& events_queue,
                               Queue<CommunityCenterStatus>& community_queue,
                               Queue<ChestContents>& chest_queue, ClientProtocol& protocol):
        receive_queue(receive_queue),
        inventory_queue(inventory_queue),
        multiplayer_queue(multiplayer_queue),
        chat_queue(chat_queue),
        events_queue(events_queue),
        community_queue(community_queue),
        chest_queue(chest_queue),
        protocol(protocol) {
    register_handlers();
}

void ReceiverThread::register_handlers() {
    handlers[ServerEventType::WORLD_SNAPSHOT] = [this]() {
        receive_queue.push(protocol.receive_world_snapshot());
    };
    handlers[ServerEventType::JOIN_RESPONSE] = [this]() { protocol.receive_join_response(); };
    handlers[ServerEventType::INVENTORY_UPDATE] = [this]() {
        inventory_queue.push(protocol.receive_inventory());
    };
    handlers[ServerEventType::MULTIPLAYER_STATUS] = [this]() {
        multiplayer_queue.push(protocol.receive_multiplayer_status());
    };
    handlers[ServerEventType::CHAT_BROADCAST] = [this]() {
        chat_queue.push(protocol.receive_chat_message());
    };
    handlers[ServerEventType::GAME_EVENTS] = [this]() {
        events_queue.push(protocol.receive_game_events());
    };
    handlers[ServerEventType::COMMUNITY_CENTER_STATUS] = [this]() {
        community_queue.push(protocol.receive_community_center_status());
    };
    handlers[ServerEventType::CHEST_CONTENTS] = [this]() {
        chest_queue.push(protocol.receive_chest_contents());
    };
}

void ReceiverThread::run() {
    while (should_keep_running()) {
        try {
            ServerEventType type = protocol.receive_event_type();
            if (protocol.is_connection_closed()) {
                break;
            }
            auto it = handlers.find(type);
            if (it == handlers.end()) {
                break;
            }
            it->second();
        } catch (const std::exception& e) {
            break;
        }
    }
}
