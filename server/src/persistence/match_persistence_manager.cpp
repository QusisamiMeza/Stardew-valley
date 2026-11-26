#include "match_persistence_manager.h"

#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

MatchPersistenceManager::MatchPersistenceManager(std::shared_ptr<SaveRepository> saves):
        saves(std::move(saves)) {}

void MatchPersistenceManager::persist(const GameSave& metadata, const World& world,
                                      const std::map<std::string, PlayerSave>& pending_players,
                                      const std::string& match_code) {
    if (!saves || !saves->is_enabled()) {
        return;
    }
    try {
        saves->save(build_save(metadata, world, pending_players, match_code));
    } catch (const std::exception& e) {
        std::cerr << "MatchPersistenceManager: error guardando estado: " << e.what() << std::endl;
    }
}

GameSave MatchPersistenceManager::build_save(
        const GameSave& metadata, const World& world,
        const std::map<std::string, PlayerSave>& pending_players,
        const std::string& match_code) const {
    GameSave save = metadata;
    save.game_name = match_code;
    save.current_day = world.current_day();
    save.robin_page = world.get_town().robin_page();
    save.market_bonus_active = world.get_town().is_market_bonus_active();
    save.market_bonus_pending = world.get_town().is_market_bonus_pending();
    save.farm_tiles = world.save_farm();
    save.animals = world.save_animals();
    save.chests = world.save_chests();
    save.furniture = world.save_furniture();
    save.beds = world.save_beds();
    save.bundles = world.save_bundles();

    std::vector<PlayerSave> active_players = world.save_players();
    std::map<std::string, PlayerSave> all_players = pending_players;
    for (auto& active: active_players) {
        all_players[active.name] = std::move(active);
    }

    save.players.clear();
    save.players.reserve(all_players.size());
    for (auto& [name, p_save]: all_players) {
        save.players.push_back(std::move(p_save));
    }

    return save;
}
