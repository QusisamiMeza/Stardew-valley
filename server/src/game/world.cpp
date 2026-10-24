#include "world.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

const Position DEFAULT_SPAWN_POSITION(1.0f, 1.0f);

World::World(Map world_map): world_map(std::move(world_map)), players() {}

bool World::set_map(const Map& new_map) {
    if (!players.empty()) {
        return false;
    }

    world_map = new_map;
    return true;
}

bool World::add_player(uint32_t id, const std::string& name) {
    if (players.count(id) != 0) {
        return false;
    }

    const Zone* spawn_zone = world_map.farm_zone();

    if (spawn_zone == nullptr) {
        return false;
    }

    const uint16_t spawn_zone_id = spawn_zone->id();
    const Position spawn = spawn_point_in(*spawn_zone);

    players.emplace(id, Player(id, name, spawn_zone_id, spawn));
    return true;
}

void World::remove_player(uint32_t id) { players.erase(id); }

bool World::has_player(uint32_t id) const { return players.count(id) != 0; }

bool World::has_player_name(const std::string& name) const {
    return std::any_of(players.begin(), players.end(),
                       [&name](const auto& entry) { return entry.second.name() == name; });
}

std::size_t World::player_count() const { return players.size(); }

const Player* World::player(uint32_t id) const {
    auto it = players.find(id);
    if (it == players.end()) {
        return nullptr;
    }
    return &it->second;
}

void World::apply_command(uint32_t id, const MoveInput& input) {
    auto it = players.find(id);
    if (it == players.end()) {
        return;
    }
    it->second.set_move_input(input);
}

void World::update(float delta_seconds) {
    for (auto& [id, current_player]: players) {
        const Zone* zone = zone_of(current_player);
        if (zone == nullptr) {
            continue;
        }
        move_player(*zone, current_player, current_player.next_position(delta_seconds));
        check_portal(current_player);
    }
}

const Zone* World::zone_of(const Player& player) const {
    return world_map.find_zone(player.zone_id());
}

void World::move_player(const Zone& zone, Player& player, Position target) {
    Position current = player.position();

    // `target` es una posicion ABSOLUTA (la que devuelve next_position), no un
    // desplazamiento. Se prueba eje por eje: aunque X no entre, se prueba Y
    // sobre la X que quedo, y asi contra un obstaculo el jugador desliza en
    // vez de trabarse.
    if (can_stand_at(zone, player, Position(target.x, current.y))) {
        current.x = target.x;
    }

    if (can_stand_at(zone, player, Position(current.x, target.y))) {
        current.y = target.y;
    }

    player.set_position(current);
}

bool World::can_stand_at(const Zone& zone, const Player& player, Position feet) const {
    if (zone.is_solid_at(tile_coord(feet.x), tile_coord(feet.y))) {
        return false;
    }

    Body candidate = player.get_body();
    candidate.pos = feet;
    return !hits_another_player(player, candidate);
}

bool World::hits_another_player(const Player& mover, const Body& candidate) const {
    for (const auto& [id, other]: players) {
        if (other == mover) {
            continue;
        }
        if (candidate.collides_with(other.get_body())) {
            return true;
        }
    }
    return false;
}

void World::check_portal(Player& player) {
    const Zone* zone = zone_of(player);
    if (zone == nullptr) {
        return;
    }

    const EntitySpawn* portal = portal_at(*zone, player.position());

    if (portal == nullptr) {
        player.set_portal_latched(false);
        return;
    }

    if (player.is_portal_latched()) {
        return;
    }

    const Zone* destination = world_map.find_zone(portal->target_zone);

    if (destination == nullptr) {
        return;
    }

    player.set_zone_id(destination->id());
    player.set_position(Position(portal->target_x, portal->target_y));
    player.set_portal_latched(true);
}

const EntitySpawn* World::portal_at(const Zone& zone, Position pos) const {
    const std::vector<EntitySpawn>& entities = zone.entities();
    auto it =
            std::find_if(entities.begin(), entities.end(), [this, pos](const EntitySpawn& entity) {
                return entity.kind == EntityKind::PORTAL &&
                       tile_coord(entity.x) == tile_coord(pos.x) &&
                       tile_coord(entity.y) == tile_coord(pos.y);
            });
    return it != entities.end() ? &*it : nullptr;
}

uint16_t World::tile_coord(float value) const {
    const float floored = std::floor(value);
    if (floored < 0.0f || floored > static_cast<float>(UINT16_MAX)) {
        return UINT16_MAX;
    }
    return static_cast<uint16_t>(floored);
}

Position World::spawn_point_in(const Zone& zone) const {
    const EntitySpawn* spawn = zone.find_entity(EntityKind::SPAWN_POINT);
    if (spawn == nullptr) {
        return DEFAULT_SPAWN_POSITION;
    }
    return Position(spawn->x, spawn->y);
}

void World::fill_snapshot(WorldSnapshot& out) const {
    out.players.reserve(players.size());
    for (const auto& [id, current_player]: players) {
        out.players.push_back(current_player.to_snapshot());
    }
}
