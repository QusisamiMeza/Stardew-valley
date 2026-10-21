#include "world.h"

#include <cmath>
#include <utility>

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
    uint16_t spawn_zone_id = 0;
    Position spawn(1.0f, 1.0f);
    if (spawn_zone != nullptr) {
        spawn_zone_id = spawn_zone->id();
        spawn = spawn_point_in(*spawn_zone);
    } else {
        // Mapa sin granja: solo posible si no paso por el MapRegistry (que
        // valida justamente eso). Respaldo en (1, 1) para no dejar al jugador
        // en el vacio.
        spawn_zone_id = world_map.zones().empty() ? 0 : world_map.zones().front().id();
    }

    players.emplace(id, Player(id, name, spawn_zone_id, spawn));
    return true;
}

void World::remove_player(uint32_t id) { players.erase(id); }

bool World::has_player(uint32_t id) const { return players.count(id) != 0; }

bool World::has_player_name(const std::string& name) const {
    for (const auto& entry : players) {
        if (entry.second.name() == name) {
            return true;
        }
    }
    return false;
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
    // Mueve a cada jugador y revisa portales.
    for (auto& [id, player]: players) {
        const Zone* zone = zone_of(player);
        if (zone == nullptr) {
            // Zona que ya no existe en el mapa: el jugador queda donde esta
            // (no deberia pasar: set_map solo cambia con el mundo vacio).
            continue;
        }
        move_player(*zone, player, player.next_position(delta_seconds));
        check_portal(player);
    }
}

const Zone* World::zone_of(const Player& player) const {
    // Referencia prestada: la memoria la posee world_map.
    return world_map.find_zone(player.zone_id());
}

void World::move_player(const Zone& zone, Player& player, Position target) {
    Position current = player.position();

    if (!zone.is_solid_at(tile_coord(target.x), tile_coord(current.y))) {
        current.x = target.x;
    }
    if (!zone.is_solid_at(tile_coord(current.x), tile_coord(target.y))) {
        current.y = target.y;
    }
    player.set_position(current);
}

void World::check_portal(Player& player) {
    const Zone* zone = zone_of(player);
    if (zone == nullptr) {
        return;
    }

    const EntitySpawn* portal = portal_at(*zone, player.position());
    if (portal == nullptr) {
        // Ya despejo el portal anterior: puede usar el proximo.
        player.set_portal_latched(false);
        return;
    }
    if (player.is_portal_latched()) {
        // Acaba de teletransportarse y el destino es un portal
        return;
    }

    const Zone* destination = world_map.find_zone(portal->target_zone);
    if (destination == nullptr) {
        // Mapa que no paso por el validador: se ignora el portal.
        return;
    }
    player.set_zone_id(destination->id());
    player.set_position(Position(portal->target_x, portal->target_y));
    player.set_portal_latched(true);
}

const EntitySpawn* World::portal_at(const Zone& zone, Position pos) const {
    for (const EntitySpawn& entity : zone.entities()) {
        if (entity.kind == EntityKind::PORTAL && tile_coord(entity.x) == tile_coord(pos.x) &&
            tile_coord(entity.y) == tile_coord(pos.y)) {
            // Referencia prestada: la memoria la posee la Zone.
            return &entity;
        }
    }
    return nullptr;
}

uint16_t World::tile_coord(float value) const {
    const float floored = std::floor(value);
    // Fuera de rango devuelve un valor que is_solid_at trata como sólido
    if (floored < 0.0f || floored > static_cast<float>(UINT16_MAX)) {
        return UINT16_MAX;
    }
    return static_cast<uint16_t>(floored);
}

Position World::spawn_point_in(const Zone& zone) const {
    const EntitySpawn* spawn = zone.find_entity(EntityKind::SPAWN_POINT);
    if (spawn == nullptr) {
        return Position(1.0f, 1.0f);
    }
    return Position(spawn->x, spawn->y);
}

void World::fill_snapshot(WorldSnapshot& out) const {
    out.players.reserve(players.size());
    for (const auto& [id, player]: players) {
        out.players.push_back(player.to_snapshot());
    }
}
