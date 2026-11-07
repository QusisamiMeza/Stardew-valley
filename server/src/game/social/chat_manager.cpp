#include "chat_manager.h"

#include <algorithm>
#include <cctype>
#include <optional>

#include "../game_limits.h"

namespace {

bool is_blank(const std::string& text) {
    return std::all_of(text.begin(), text.end(),
                       [](unsigned char c) { return std::isspace(c) != 0; });
}

// Se acepta el "@" pero el server procesa todo sin eso (en el cliente hay que parsearlo y mandarlo
// sin @ aunque se use)
std::string strip_at(std::string name) {
    if (!name.empty() && name.front() == '@') {
        name.erase(0, 1);
    }
    return name;
}

}  // namespace

ChatManager::ChatManager(World& world, GameLoopDelegate& delegate):
        world(world), delegate(delegate), handlers() {
    register_handlers();
}

void ChatManager::register_handlers() {
    handlers[ChatMessageType::PUBLIC] = [this](uint32_t, const Player& sender,
                                               const ChatMessage& message) {
        handle_public(sender, message);
    };

    handlers[ChatMessageType::PRIVATE] = [this](uint32_t sender_id, const Player& sender,
                                                const ChatMessage& message) {
        handle_private(sender_id, sender, message);
    };

    handlers[ChatMessageType::NPC_COMMAND] = [this](uint32_t sender_id, const Player& sender,
                                                    const ChatMessage& message) {
        handle_npc_command(sender_id, sender, message);
    };
}

void ChatManager::handle(uint32_t sender_id, const ChatMessage& message) {
    const Player* sender = world.player(sender_id);
    if (sender == nullptr) {
        return;
    }

    const auto it = handlers.find(message.type);
    if (it == handlers.end()) {
        return;
    }

    if (is_blank(message.message)) {
        return;
    }

    if (message.message.size() > MAX_CHAT_MESSAGE_LENGTH) {
        send_system_info(sender_id, "El mensaje es demasiado largo.");
        return;
    }

    it->second(sender_id, *sender, message);
}

void ChatManager::handle_public(const Player& sender, const ChatMessage& message) {
    ChatMessage out{ChatMessageType::PUBLIC, sender.name(), "", message.message};
    delegate.broadcast_chat(out);
}

void ChatManager::handle_private(uint32_t sender_id, const Player& sender,
                                 const ChatMessage& message) {
    const std::string target_name = strip_at(message.target_name);

    if (target_name.empty()) {
        send_system_info(sender_id, "Falta el destinatario del mensaje privado.");
        return;
    }

    if (target_name.size() > MAX_PLAYER_NAME_LENGTH) {
        send_system_info(sender_id, "Destinatario inválido.");
        return;
    }

    const std::optional<uint32_t> target_id = world.player_id_by_name(target_name);
    if (!target_id) {
        send_system_info(sender_id, "El jugador " + target_name + " no esta conectado.");
        return;
    }

    if (*target_id == sender_id) {
        send_system_info(sender_id, "No podes enviarte un mensaje privado a vos mismo.");
        return;
    }

    ChatMessage out{ChatMessageType::PRIVATE, sender.name(), target_name, message.message};
    delegate.deliver_chat(*target_id, out);
    delegate.deliver_chat(sender_id, out);
}

void ChatManager::handle_npc_command(uint32_t sender_id, const Player& sender,
                                     const ChatMessage& message) {
    const std::string target_name = strip_at(message.target_name);
    if (target_name.empty()) {
        send_system_info(sender_id, "Falta el nombre del comerciante.");
        return;
    }

    Merchant* merchant = world.find_merchant(target_name);
    if (merchant == nullptr) {
        send_system_info(sender_id, "El comerciante '" + target_name + "' no existe.");
        return;
    }

    std::string command_name;
    std::string arguments;
    const std::size_t space_pos = message.message.find(' ');
    if (space_pos != std::string::npos) {
        command_name = message.message.substr(0, space_pos);
        arguments = message.message.substr(space_pos + 1);
    } else {
        command_name = message.message;
    }

    Player* player = world.player(sender_id);
    if (player == nullptr) {
        return;
    }

    const std::string response_text = merchant->handle_command(*player, command_name, arguments);

    // Le devolvemos la respuesta al jugador a través del chat
    ChatMessage reply{ChatMessageType::NPC_COMMAND, merchant->get_name(), sender.name(), response_text};
    delegate.deliver_chat(sender_id, reply);
}


void ChatManager::send_system_info(uint32_t client_id, const std::string& text) {
    ChatMessage out{ChatMessageType::SYSTEM_INFO, "Servidor", "", text};
    delegate.deliver_chat(client_id, out);
}
