#ifndef CHAT_MANAGER_H
#define CHAT_MANAGER_H

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>

#include "../../../../common/protocol/messages/chat_message.h"
#include "../game_loop_delegate.h"
#include "../player.h"
#include "../town/community_center_command.h"
#include "../world.h"

enum class CommandDelivery { SYSTEM, NPC };

struct MerchantCommandConfig {
    CommandDelivery delivery;
};

// Procesa los mensajes de chat de una partida
class ChatManager {
public:
    ChatManager(World& world, GameLoopDelegate& delegate);

    // Procesa un mensaje de chat enviado por `sender_id`.
    void handle(uint32_t sender_id, const ChatMessage& message);

    // Envia un aviso del servidor a todos los jugadores conectados.
    void broadcast_system_info(const std::string& text);

    // Envia un aviso del servidor a un jugador puntual.
    void send_system_info(uint32_t client_id, const std::string& text);

    ChatManager(const ChatManager&) = delete;
    ChatManager& operator=(const ChatManager&) = delete;

private:
    World& world;
    GameLoopDelegate& delegate;
    CommunityCenterCommand community_center_command;

    std::map<ChatMessageType, std::function<void(uint32_t, const Player&, const ChatMessage&)>>
            handlers;
    std::unordered_map<std::string,
                       std::function<void(uint32_t sender_id, const std::string& arguments)>>
            global_commands;
    std::unordered_map<std::string, MerchantCommandConfig> merchant_commands;

    void register_handlers();
    void register_commands();

    void handle_public(const Player& sender, const ChatMessage& message);
    void handle_private(uint32_t sender_id, const Player& sender, const ChatMessage& message);
    void handle_npc_command(uint32_t sender_id, const Player& sender, const ChatMessage& message);
    Merchant* resolve_merchant(uint32_t sender_id, const std::string& target_name);

    std::pair<std::string, std::string> split_command(const std::string& text);
};

#endif  // CHAT_MANAGER_H
