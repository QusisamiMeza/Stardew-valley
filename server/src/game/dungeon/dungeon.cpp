#include "dungeon.h"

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

bool Dungeon::handle_sword(Player& player, const Zone& zone, TilePos tile, uint16_t energy_cost) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->hit_enemy(player, tile, energy_cost);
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
