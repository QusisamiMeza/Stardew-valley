#ifndef GIFT_MANAGER_H
#define GIFT_MANAGER_H

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../../common/protocol/messages/chat_message.h"
#include "../../../../common/protocol/protocol_enums.h"
#include "../game_event_log.h"
#include "../game_loop_delegate.h"
#include "../world.h"

struct PendingGift {
    uint32_t giver_id;
    uint32_t receiver_id;
    ItemType item_type;
    uint8_t quality;
};

class GiftManager {
public:
    GiftManager(World& world, GameLoopDelegate& delegate, GameEventLog& event_log);

    ~GiftManager() = default;

    // Da un regalo de giver_id a receiver_id.
    void make_gift(uint32_t giver_id, uint32_t receiver_id);

    // Procesa un comando de aceptacion o rechazo de regalo (/accept, /decline)
    bool handle_command(uint32_t client_id, const std::string& command_name);

    // Verifica que los jugadores con regalos pendientes sigan en alcance y zona.
    void update_distances();

    // Cancela cualquier regalo pendiente asociado a un jugador que se desconecto.
    void cancel_player_gifts(uint32_t player_id);

    GiftManager(const GiftManager&) = delete;
    GiftManager& operator=(const GiftManager&) = delete;

    GiftManager(GiftManager&&) = default;
    GiftManager& operator=(GiftManager&&) = default;

private:
    World& world;
    GameLoopDelegate& delegate;
    GameEventLog& event_log;
    std::unordered_map<std::string, std::function<void(uint32_t)>> command_handlers;
    std::unordered_map<uint32_t, PendingGift> pending_by_receiver;

    void register_command_handlers();
    void handle_accept(uint32_t receiver_id);
    void handle_decline(uint32_t receiver_id);

    bool is_giver_busy(uint32_t giver_id) const;
    bool is_receiver_busy(uint32_t receiver_id) const;

    bool validate_giver_status(const Player* giver, uint32_t giver_id) const;
    bool validate_receiver_status(const Player* receiver, uint32_t receiver_id,
                                  uint32_t giver_id) const;
    bool validate_proximity(uint32_t giver_id, uint32_t receiver_id,
                            const std::string& receiver_name) const;
    bool validate_giftable_slot(const Player& giver, uint32_t giver_id) const;
    bool validate_inventory_space(const Player& receiver, uint32_t giver_id,
                                  const std::string& receiver_name, ItemType type,
                                  uint8_t quality) const;

    void execute_gift_transfer(Player& giver, Player& receiver, const PendingGift& gift);
    void notify_system(uint32_t client_id, const std::string& text);
    std::string extract_command_name(const std::string& text) const;
};

#endif  // GIFT_MANAGER_H
