#include "cheat_manager.h"

#include "world.h"

CheatManager::CheatManager(World& world): world(world), handlers() { register_handlers(); }

void CheatManager::register_handlers() {
    handlers[CheatType::SET_HEALTH] = [this](uint32_t id, int32_t val) {
        handle_set_health(id, val);
    };
    handlers[CheatType::SET_ENERGY] = [this](uint32_t id, int32_t val) {
        handle_set_energy(id, val);
    };
    handlers[CheatType::ADD_GOLD] = [this](uint32_t id, int32_t val) { handle_add_gold(id, val); };
    handlers[CheatType::WATER_ALL_CROPS] = [this](uint32_t id, int32_t val) {
        handle_water_all_crops(id, val);
    };
    handlers[CheatType::FEED_ALL_ANIMALS] = [this](uint32_t id, int32_t val) {
        handle_feed_all_animals(id, val);
    };
    handlers[CheatType::COMPLETE_BUNDLE] = [this](uint32_t id, int32_t val) {
        handle_complete_bundle(id, val);
    };
    handlers[CheatType::COMPLETE_ALL_BUNDLES] = [this](uint32_t id, int32_t val) {
        handle_complete_all_bundles(id, val);
    };
    handlers[CheatType::ADVANCE_DUNGEON_LEVEL] = [this](uint32_t id, int32_t val) {
        handle_advance_dungeon_level(id, val);
    };
}

void CheatManager::handle(uint32_t client_id, const Cheat& cheat) {
    auto it = handlers.find(cheat.type);
    if (it != handlers.end()) {
        it->second(client_id, cheat.value);
    }
}

void CheatManager::handle_set_health(uint32_t client_id, int32_t value) {
    if (value >= 0) {
        world.set_player_health(client_id, static_cast<uint16_t>(value));
    }
}

void CheatManager::handle_set_energy(uint32_t client_id, int32_t value) {
    if (value >= 0) {
        world.set_player_energy(client_id, static_cast<uint16_t>(value));
    }
}

void CheatManager::handle_add_gold(uint32_t client_id, int32_t value) {
    if (value >= 0) {
        world.add_player_gold(client_id, static_cast<uint32_t>(value));
    } else {
        world.remove_player_gold(client_id, static_cast<uint32_t>(-value));
    }
}

void CheatManager::handle_water_all_crops(uint32_t, int32_t) { world.water_all_farm(); }

void CheatManager::handle_feed_all_animals(uint32_t, int32_t) { world.feed_all_animals(); }

void CheatManager::handle_complete_bundle(uint32_t, int32_t value) {
    if (value > 0) {
        world.complete_bundle(static_cast<BundleType>(value));
    }
}

void CheatManager::handle_complete_all_bundles(uint32_t, int32_t) { world.complete_all_bundles(); }

void CheatManager::handle_advance_dungeon_level(uint32_t client_id, int32_t value) {
    world.advance_player_dungeon_level(client_id, value);
}
