#include "gift_manager.h"

#include "../game_limits.h"

GiftManager::GiftManager(World& world, GameLoopDelegate& delegate, GameEventLog& event_log):
        world(world),
        delegate(delegate),
        event_log(event_log),
        command_handlers(),
        pending_by_receiver() {
    register_command_handlers();
}

void GiftManager::register_command_handlers() {
    command_handlers["/accept"] = [this](uint32_t receiver_id) { handle_accept(receiver_id); };
    command_handlers["/decline"] = [this](uint32_t receiver_id) { handle_decline(receiver_id); };
}

bool GiftManager::handle_command(uint32_t client_id, const std::string& text) {
    const std::string command_name = extract_command_name(text);
    const auto it = command_handlers.find(command_name);
    if (it == command_handlers.end()) {
        return false;
    }
    it->second(client_id);
    return true;
}

std::string GiftManager::extract_command_name(const std::string& text) const {
    const std::size_t space_pos = text.find(' ');
    if (space_pos == std::string::npos) {
        return text;
    }
    return text.substr(0, space_pos);
}

bool GiftManager::is_giver_busy(uint32_t giver_id) const {
    for (const auto& [receiver_id, gift]: pending_by_receiver) {
        if (gift.giver_id == giver_id) {
            return true;
        }
    }
    return false;
}

bool GiftManager::is_receiver_busy(uint32_t receiver_id) const {
    return pending_by_receiver.find(receiver_id) != pending_by_receiver.end();
}

bool GiftManager::validate_giver_status(const Player* giver, uint32_t giver_id) const {
    if (giver == nullptr) {
        return false;
    }
    if (giver->is_unconscious()) {
        const_cast<GiftManager*>(this)->notify_system(
                giver_id, "No podes realizar acciones porque no tenes energia.");
        return false;
    }
    if (is_giver_busy(giver_id)) {
        const_cast<GiftManager*>(this)->notify_system(
                giver_id, "Ya tenes una propuesta de regalo pendiente esperando respuesta.");
        return false;
    }
    if (is_receiver_busy(giver_id)) {
        const_cast<GiftManager*>(this)->notify_system(
                giver_id, "Tenes un regalo pendiente por responder. Escribi /accept o /decline.");
        return false;
    }
    return true;
}

bool GiftManager::validate_receiver_status(const Player* receiver, uint32_t receiver_id,
                                           uint32_t giver_id) const {
    if (receiver == nullptr) {
        const_cast<GiftManager*>(this)->notify_system(giver_id, "El jugador no esta conectado.");
        return false;
    }
    if (receiver->is_unconscious()) {
        const_cast<GiftManager*>(this)->notify_system(giver_id, "El jugador esta inconsciente.");
        return false;
    }
    if (is_receiver_busy(receiver_id) || is_giver_busy(receiver_id)) {
        const_cast<GiftManager*>(this)->notify_system(
                giver_id, receiver->name() + " ya tiene un regalo pendiente.");
        return false;
    }
    return true;
}

bool GiftManager::validate_proximity(uint32_t giver_id, uint32_t receiver_id,
                                     const std::string& receiver_name) const {
    if (world.are_players_in_reach(giver_id, receiver_id, INTERACTION_REACH)) {
        return true;
    }
    const_cast<GiftManager*>(this)->notify_system(
            giver_id, "Estas demasiado lejos de " + receiver_name + " para darle un regalo.");
    return false;
}

bool GiftManager::validate_giftable_slot(const Player& giver, uint32_t giver_id) const {
    const InventorySlot& slot = giver.get_equipped_slot();
    if (giver.can_be_gifted(slot.type) && slot.quantity > 0) {
        return true;
    }
    const_cast<GiftManager*>(this)->notify_system(
            giver_id, "No podes regalar herramientas de trabajo ni las manos vacias.");
    return false;
}

bool GiftManager::validate_inventory_space(const Player& receiver, uint32_t giver_id,
                                           const std::string& receiver_name, ItemType type,
                                           uint8_t quality) const {
    if (receiver.available_space_for(type, quality) > 0) {
        return true;
    }
    const_cast<GiftManager*>(this)->notify_system(
            giver_id, "El inventario de " + receiver_name + " esta lleno.");
    return false;
}

void GiftManager::make_gift(uint32_t giver_id, uint32_t receiver_id) {
    if (giver_id == receiver_id) {
        notify_system(giver_id, "No podes hacerte un regalo a vos mismo.");
        return;
    }

    const Player* giver = world.player(giver_id);
    if (!validate_giver_status(giver, giver_id)) {
        return;
    }

    const Player* receiver = world.player(receiver_id);
    if (!validate_receiver_status(receiver, receiver_id, giver_id)) {
        return;
    }

    if (!validate_proximity(giver_id, receiver_id, receiver->name())) {
        return;
    }

    if (!validate_giftable_slot(*giver, giver_id)) {
        return;
    }

    const InventorySlot& slot = giver->get_equipped_slot();
    if (!validate_inventory_space(*receiver, giver_id, receiver->name(), slot.type, slot.quality)) {
        return;
    }

    pending_by_receiver[receiver_id] = PendingGift{giver_id, receiver_id, slot.type, slot.quality};

    notify_system(giver_id,
                  "Le ofreciste un regalo a " + receiver->name() + ". Esperando respuesta...");
    notify_system(receiver_id, giver->name() + " quiere darte un regalo. Escribi /accept para "
                                               "aceptarlo, /decline para rechazarlo.");
}

void GiftManager::execute_gift_transfer(Player& giver, Player& receiver, const PendingGift& gift) {
    giver.consume_equipped();
    receiver.add_item(gift.item_type, 1, gift.quality);

    delegate.send_inventory(gift.giver_id, giver.to_inventory());
    delegate.send_inventory(gift.receiver_id, receiver.to_inventory());

    event_log.record(GameEvent{.type = GameEventType::GIFT_RECEIVED,
                               .actor_id = gift.receiver_id,
                               .zone_id = receiver.zone_id(),
                               .tile_x = tile_coord(receiver.position().x),
                               .tile_y = tile_coord(receiver.position().y)});

    notify_system(gift.giver_id, receiver.name() + " acepto tu regalo.");
    notify_system(gift.receiver_id, "Aceptaste el regalo de " + giver.name() + ".");
}

void GiftManager::handle_accept(uint32_t receiver_id) {
    const auto it = pending_by_receiver.find(receiver_id);
    if (it == pending_by_receiver.end()) {
        notify_system(receiver_id, "No tenes ningun regalo pendiente para aceptar.");
        return;
    }

    const PendingGift gift = it->second;
    pending_by_receiver.erase(it);

    Player* giver = world.player(gift.giver_id);
    if (giver == nullptr) {
        notify_system(receiver_id, "El jugador que te ofrecio el regalo se desconecto.");
        return;
    }

    Player* receiver = world.player(receiver_id);
    if (receiver == nullptr) {
        return;
    }

    if (!world.are_players_in_reach(gift.giver_id, receiver_id, INTERACTION_REACH)) {
        notify_system(gift.giver_id, "El regalo fue cancelado porque se alejaron.");
        notify_system(receiver_id, "El regalo fue cancelado porque se alejaron.");
        return;
    }

    const InventorySlot& slot = giver->get_equipped_slot();
    if (slot.type != gift.item_type || slot.quality != gift.quality || slot.quantity == 0) {
        notify_system(gift.giver_id, "Ya no tenes el objeto equipado para regalar.");
        notify_system(receiver_id, giver->name() + " ya no tiene el objeto disponible.");
        return;
    }

    if (receiver->available_space_for(gift.item_type, gift.quality) == 0) {
        notify_system(receiver_id, "Tu inventario esta lleno.");
        notify_system(gift.giver_id, "El inventario de " + receiver->name() + " esta lleno.");
        return;
    }

    execute_gift_transfer(*giver, *receiver, gift);
}

void GiftManager::handle_decline(uint32_t receiver_id) {
    const auto it = pending_by_receiver.find(receiver_id);
    if (it == pending_by_receiver.end()) {
        notify_system(receiver_id, "No tenes ningun regalo pendiente para rechazar.");
        return;
    }

    const PendingGift gift = it->second;
    pending_by_receiver.erase(it);

    const Player* giver = world.player(gift.giver_id);
    const Player* receiver = world.player(receiver_id);

    const std::string receiver_name = receiver != nullptr ? receiver->name() : "El destinatario";
    const std::string giver_name = giver != nullptr ? giver->name() : "El emisor";

    if (giver != nullptr) {
        notify_system(gift.giver_id, receiver_name + " rechazo tu regalo.");
    }
    if (receiver != nullptr) {
        notify_system(receiver_id, "Rechazaste el regalo de " + giver_name + ".");
    }
}

void GiftManager::update_distances() {
    if (pending_by_receiver.empty()) {
        return;
    }

    std::vector<uint32_t> canceled_receivers;
    for (const auto& [receiver_id, gift]: pending_by_receiver) {
        if (!world.are_players_in_reach(gift.giver_id, receiver_id, INTERACTION_REACH)) {
            canceled_receivers.push_back(receiver_id);
        }
    }

    for (const uint32_t receiver_id: canceled_receivers) {
        const auto it = pending_by_receiver.find(receiver_id);
        if (it == pending_by_receiver.end()) {
            continue;
        }
        const PendingGift gift = it->second;
        pending_by_receiver.erase(it);

        notify_system(gift.giver_id, "El regalo fue cancelado porque se alejaron.");
        notify_system(gift.receiver_id, "El regalo fue cancelado porque se alejaron.");
    }
}

void GiftManager::cancel_player_gifts(uint32_t player_id) {
    std::vector<uint32_t> to_remove;
    for (const auto& [receiver_id, gift]: pending_by_receiver) {
        if (gift.giver_id == player_id || gift.receiver_id == player_id) {
            to_remove.push_back(receiver_id);
        }
    }

    for (const uint32_t receiver_id: to_remove) {
        const auto it = pending_by_receiver.find(receiver_id);
        if (it == pending_by_receiver.end()) {
            continue;
        }
        const PendingGift gift = it->second;
        pending_by_receiver.erase(it);

        const uint32_t remaining_id = gift.giver_id == player_id ? gift.receiver_id : gift.giver_id;
        notify_system(remaining_id, "El intercambio de regalo fue cancelado.");
    }
}

void GiftManager::notify_system(uint32_t client_id, const std::string& text) {
    ChatMessage out{ChatMessageType::SYSTEM_INFO, "Servidor", "", text};
    delegate.deliver_chat(client_id, out);
}
