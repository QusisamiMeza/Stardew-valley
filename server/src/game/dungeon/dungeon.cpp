#include "dungeon.h"

#include <utility>

Dungeon::Dungeon() : mineral_catalog(), rooms() {}

void Dungeon::initialize(Map& world_map) {
    rooms.clear();

    for (auto& zone : world_map.zones()) {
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
    for (auto& room : rooms) {
        if (room.get_zone_id() == zone_id) {
            return &room;
        }
    }
    return nullptr;
}

const Room* Dungeon::find_room(uint16_t zone_id) const {
    for (const auto& room : rooms) {
        if (room.get_zone_id() == zone_id) {
            return &room;
        }
    }
    return nullptr;
}

bool Dungeon::handle_pickaxe(Player& player, Zone& zone, TilePos tile) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->hit_rock(player, zone, tile, mineral_catalog);
}

bool Dungeon::handle_interaction(Player& player, Zone& zone, TilePos tile) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->open_chest(player, tile);
}

void Dungeon::advance_day(Map& world_map) {
    for (auto& room : rooms) {
        Zone* zone = world_map.find_zone(room.get_zone_id());
        if (zone == nullptr) {
            continue;
        }

        room.clear_minerals(*zone);
        room.spawn_minerals(*zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM);
        room.spawn_enemies(*zone);
    }
}

const std::vector<Room>& Dungeon::get_rooms() const {
    return rooms;
}

const MineralCatalog& Dungeon::get_catalog() const {
    return mineral_catalog;
}

