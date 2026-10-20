#include "world.h"
#include <algorithm>

World::World(float width, float height): width(width), height(height) {}

bool World::add_player(uint32_t id, Position spawn) {
    return players.emplace(id, Player(id, clamp(spawn))).second;
}

void World::remove_player(uint32_t id) { players.erase(id); }

void World::apply_command(uint32_t id, const MoveInput& input) {
    auto it = players.find(id);
    if (it == players.end()) {
        return;
    }
    it->second.set_move_input(input);
}

void World::update(float delta_seconds) {
    for (auto& [id, player]: players) {
        player.set_position(clamp(player.next_position(delta_seconds)));
    }
}

Position World::clamp(Position p) const {
    return Position(std::clamp(p.x, 0.0f, width), std::clamp(p.y, 0.0f, height));
}

void World::fill_snapshot(WorldSnapshot& out) const {
    for (const auto& [id, player]: players) {
        out.players.push_back(player.to_snapshot());
    }
}
