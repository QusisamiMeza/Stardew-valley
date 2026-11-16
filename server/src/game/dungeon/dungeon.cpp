#include "dungeon.h"

#include <algorithm>
#include <utility>

Dungeon::Dungeon(): mineral_catalog(), rooms() {}

void Dungeon::initialize(Map& world_map) {
    rooms.clear();

    for (auto& zone: world_map.zones()) {
        if (zone.type() != ZoneType::DUNGEON) {
            continue;
        }

        Room room(zone.id(), zone.dungeon_level());
        room.load_editor_hints(zone);
        room.spawn_minerals(zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM);
        room.spawn_enemies(zone);

        rooms.push_back(std::move(room));
    }
}

Room* Dungeon::find_room(uint16_t zone_id) {
    // cppcheck-suppress useStlAlgorithm
    for (auto& room: rooms) {
        if (room.get_zone_id() == zone_id) {
            return &room;
        }
    }
    return nullptr;
}

bool Dungeon::handle_pickaxe(Player& player, Zone& zone, TilePos tile, uint16_t energy_cost) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->hit_rock(player, zone, tile, mineral_catalog, energy_cost);
}

HitEnemyResult Dungeon::handle_sword(Player& player, const Zone& zone, TilePos tile, uint16_t energy_cost) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return HitEnemyResult{false, std::nullopt};
    }

    return room->hit_enemy(player, tile, energy_cost);
}

bool Dungeon::is_skull_room(uint16_t zone_id) const {
    for (std::size_t index = 0; index < rooms.size(); ++index) {
        if (rooms[index].get_zone_id() == zone_id) {
            return rooms[index].has_skull();
        }
    }
    return false;
}

bool Dungeon::player_took_damage_in_room(uint16_t zone_id, uint32_t player_id) const {
    for (std::size_t index = 0; index < rooms.size(); ++index) {
        if (rooms[index].get_zone_id() == zone_id) {
            return rooms[index].player_took_damage(player_id);
        }
    }
    return false;
}

void Dungeon::clear_player_damage_in_room(uint16_t zone_id, uint32_t player_id) {
    Room* room = find_room(zone_id);
    if (room != nullptr) {
        room->clear_player_damage_status(player_id);
    }
}

bool Dungeon::handle_interaction(Player& player, const Zone& zone, TilePos tile) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->open_chest(player, tile);
}

void Dungeon::advance_day(Map& world_map) {
    for (const auto& room: rooms) {
        Zone* zone = world_map.find_zone(room.get_zone_id());
        if (zone == nullptr) {
            continue;
        }

        reset_room(*zone);
    }
}

void Dungeon::reset_room(Zone& zone) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return;
    }

    room->reset(zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM);
}

bool Dungeon::change_level(Player& player, const Map& world_map, int32_t levels_delta) {
    const Zone* current_zone = world_map.find_zone(player.zone_id());
    if (current_zone == nullptr || current_zone->type() != ZoneType::DUNGEON) {
        return false;
    }

    const int32_t current_level = static_cast<int32_t>(current_zone->dungeon_level());
    int64_t target_level = static_cast<int64_t>(current_level) + levels_delta;
    target_level = std::max(target_level, static_cast<int64_t>(DUNGEON_ENTRANCE_LEVEL));
    target_level = std::min(target_level, static_cast<int64_t>(DUNGEON_LAST_LEVEL));

    if (target_level == current_level) {
        return false;
    }

    const uint8_t target_level_u8 = static_cast<uint8_t>(target_level);
    const Zone* destination_zone = nullptr;
    for (const Zone& zone: world_map.zones()) {
        if (zone.type() == ZoneType::DUNGEON && zone.dungeon_level() == target_level_u8) {
            destination_zone = &zone;
            break;
        }
    }

    if (destination_zone == nullptr) {
        return false;
    }

    Position destination_pos(1.5f, 2.5f);
    if (target_level_u8 == DUNGEON_ENTRANCE_LEVEL) {
        destination_pos = Position(2.5f, 1.5f);
    }

    player.set_zone_id(destination_zone->id());
    player.set_position(destination_pos);
    player.set_move_input(MoveInput{0, 0});
    player.set_portal_latched(true);
    return true;
}

const std::vector<Room>& Dungeon::get_rooms() const { return rooms; }

const MineralCatalog& Dungeon::get_catalog() const { return mineral_catalog; }

void Dungeon::collect_bodies(std::vector<const Body*>& out) const {
    for (const auto& room: rooms) {
        room.collect_bodies(out);
    }
}

void Dungeon::update(float delta_time, const Map& map, PlayerRegistry& players,
                     const std::vector<const Body*>& obstacles, const MovementSystem& movement,
                     const std::set<uint16_t>& occupied_zones) {
    for (auto& room: rooms) {
        if (!occupied_zones.contains(room.get_zone_id())) {
            continue;
        }
        if (const Zone* zone = map.find_zone(room.get_zone_id()); zone != nullptr) {
            room.update(delta_time, *zone, players, obstacles, movement);
        }
    }
}

void Dungeon::fill_snapshot(WorldSnapshot& out, const std::set<uint16_t>& occupied_zones) const {
    for (const auto& room: rooms) {
        if (!occupied_zones.contains(room.get_zone_id())) {
            continue;
        }
        room.fill_snapshot(out);
    }
}
