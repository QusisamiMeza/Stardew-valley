#include "player_registry.h"

#include <algorithm>
#include <utility>

bool PlayerRegistry::add(Player player) {
    const uint32_t id = player.get_id();
    return players.emplace(id, std::move(player)).second;
}

void PlayerRegistry::remove(uint32_t id) { players.erase(id); }

bool PlayerRegistry::contains(uint32_t id) const { return players.count(id) != 0; }

bool PlayerRegistry::has_name(const std::string& name) const {
    return std::any_of(players.begin(), players.end(),
                       [&name](const auto& entry) { return entry.second.name() == name; });
}

std::optional<uint32_t> PlayerRegistry::id_by_name(const std::string& name) const {
    for (const auto& [id, player]: players) {
        if (player.name() == name) {
            return id;
        }
    }
    return std::nullopt;
}

std::size_t PlayerRegistry::size() const { return players.size(); }

bool PlayerRegistry::empty() const { return players.empty(); }

const Player* PlayerRegistry::find(uint32_t id) const {
    const auto it = players.find(id);
    return it == players.end() ? nullptr : &it->second;
}

Player* PlayerRegistry::find(uint32_t id) {
    const auto it = players.find(id);
    return it == players.end() ? nullptr : &it->second;
}

std::unordered_map<uint32_t, Player>& PlayerRegistry::all() { return players; }

const std::unordered_map<uint32_t, Player>& PlayerRegistry::all() const { return players; }

std::vector<PlayerSave> PlayerRegistry::to_saves() const {
    std::vector<PlayerSave> result;
    result.reserve(players.size());
    for (const auto& [id, player]: players) {
        result.push_back(player.to_save());
    }
    return result;
}

void PlayerRegistry::fill_snapshot(WorldSnapshot& out) const {
    out.players.reserve(players.size());
    for (const auto& [id, player]: players) {
        out.players.push_back(player.to_snapshot());
    }
}

void PlayerRegistry::collect_bodies(std::vector<const Body*>& out) const {
    for (const auto& [id, player]: players) {
        out.push_back(&player.get_body());
    }
}

std::set<uint16_t> PlayerRegistry::occupied_zones() const {
    std::set<uint16_t> zones;
    for (const auto& [id, player]: players) {
        zones.insert(player.zone_id());
    }
    return zones;
}
