#include "chat_manager.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <utility>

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
        world(world), delegate(delegate), community_center_command(world), handlers() {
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

    // /donar se acepta tanto desde NPC_COMMAND (cliente real) como desde PUBLIC
    // (mensajes publicos y de consola). Se intercepta antes del handler para que no
    // dependa de que haya un comerciante cerca.
    if ((message.type == ChatMessageType::PUBLIC || message.type == ChatMessageType::NPC_COMMAND) &&
        message.message.rfind("/donar", 0) == 0) {
        const std::string arguments = split_command(message.message).second;
        const std::string result = community_center_command.execute(sender_id, arguments);
        send_system_info(sender_id, result);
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
        send_system_info(sender_id, "Destinatario invalido.");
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

Merchant* ChatManager::resolve_merchant(uint32_t sender_id, const std::string& target_name) {
    if (target_name.empty()) {
        Merchant* nearby_merchant = world.find_merchant_in_reach(sender_id, INTERACTION_REACH);
        if (nearby_merchant == nullptr) {
            send_system_info(sender_id, "No hay ningun comerciante cerca.");
            return nullptr;
        }
        return nearby_merchant;
    }

    Merchant* named_merchant = world.find_merchant(target_name);
    if (named_merchant == nullptr) {
        send_system_info(sender_id, "El comerciante '" + target_name + "' no existe.");
        return nullptr;
    }

    if (!world.find_npc_in_reach(sender_id, target_name, INTERACTION_REACH)) {
        send_system_info(sender_id, "Estas demasiado lejos de " + named_merchant->get_name() + ".");
        return nullptr;
    }

    return named_merchant;
}

void ChatManager::handle_npc_command(uint32_t sender_id, const Player& sender,
                                     const ChatMessage& message) {
    const auto [command_name, arguments] = split_command(message.message);

    const std::string target_name = strip_at(message.target_name);
    Merchant* merchant = resolve_merchant(sender_id, target_name);
    if (merchant == nullptr) {
        return;
    }

    Player* player = world.player(sender_id);
    if (player == nullptr) {
        return;
    }

    const std::string response = merchant->handle_command(*player, command_name, arguments);

    ChatMessage reply{ChatMessageType::NPC_COMMAND, merchant->get_name(), sender.name(), response};
    delegate.deliver_chat(sender_id, reply);
}


void ChatManager::send_system_info(uint32_t client_id, const std::string& text) {
    ChatMessage out{ChatMessageType::SYSTEM_INFO, "Servidor", "", text};
    delegate.deliver_chat(client_id, out);
}

void ChatManager::broadcast_system_info(const std::string& text) {
    ChatMessage out{ChatMessageType::SYSTEM_INFO, "Servidor", "", text};
    delegate.broadcast_chat(out);
}

std::pair<std::string, std::string> ChatManager::split_command(const std::string& text) {
    const std::size_t space_pos = text.find(' ');
    if (space_pos == std::string::npos) {
        return {text, ""};
    }
    return {text.substr(0, space_pos), text.substr(space_pos + 1)};
}
