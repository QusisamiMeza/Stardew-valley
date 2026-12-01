#include "dungeon.h"

#include <algorithm>
#include <utility>

Dungeon::Dungeon(const MineralTable& minerals): mineral_catalog(minerals), rooms() {}

void Dungeon::initialize(Map& world_map, const CombatConfig& combat_config) {
    rooms.clear();

    for (auto& zone: world_map.zones()) {
        if (zone.type() != ZoneType::DUNGEON) {
            continue;
        }

        Room room(zone.id(), zone.dungeon_level(), combat_config);
        room.load_editor_hints(world_map, zone);
        const std::set<TilePos> reserved = reserved_spawn_tiles(zone, world_map);
        room.spawn_minerals(zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM, reserved);
        room.spawn_enemies(zone);

        rooms.push_back(std::move(room));
    }
}

Room* Dungeon::find_room(uint16_t zone_id) {
    for (auto& room: rooms) {
        // cppcheck-suppress useStlAlgorithm
        if (room.get_zone_id() == zone_id) {
            return &room;
        }
    }
    return nullptr;
}

bool Dungeon::handle_pickaxe(Player& player, Zone& zone, TilePos tile, GameEventLog& events,
                             uint16_t energy_cost) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->hit_rock(player, zone, tile, mineral_catalog, events, energy_cost);
}

HitEnemyResult Dungeon::handle_sword(Player& player, const Zone& zone, TilePos tile,
                                     uint16_t energy_cost) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return HitEnemyResult{false, std::nullopt};
    }

    return room->hit_enemy(player, tile, energy_cost);
}

bool Dungeon::is_skull_room(uint16_t zone_id) const {
    for (std::size_t index = 0; index < rooms.size(); ++index) {
        // cppcheck-suppress useStlAlgorithm
        if (rooms[index].get_zone_id() == zone_id) {
            return rooms[index].contains_skull_enemy();
        }
    }
    return false;
}

bool Dungeon::player_took_damage_in_room(uint16_t zone_id, uint32_t player_id) const {
    for (std::size_t index = 0; index < rooms.size(); ++index) {
        // cppcheck-suppress useStlAlgorithm
        if (rooms[index].get_zone_id() == zone_id) {
            return rooms[index].player_received_damage(player_id);
        }
    }
    return false;
}

void Dungeon::clear_player_damage_in_room(uint16_t zone_id, uint32_t player_id) {
    Room* room = find_room(zone_id);
    if (room != nullptr) {
        room->clear_player_damage_record(player_id);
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

        reset_room(*zone, world_map);
    }
}

void Dungeon::reset_room(Zone& zone, const Map& world_map) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return;
    }

    const std::set<TilePos> reserved = reserved_spawn_tiles(zone, world_map);
    room->reset_room_contents(zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM, reserved);
}

std::set<TilePos> Dungeon::reserved_spawn_tiles(const Zone& zone, const Map& world_map) const {
    std::set<TilePos> reserved;
    reserve_portal_targets(zone, world_map, reserved);
    reserve_next_portal_access(zone, reserved);
    return reserved;
}

void Dungeon::reserve_portal_targets(const Zone& zone, const Map& world_map,
                                     std::set<TilePos>& reserved) const {
    for (const Zone& source_zone: world_map.zones()) {
        for (const EntitySpawn& entity: source_zone.entities()) {
            if (entity.kind != EntityKind::PORTAL || entity.target_zone != zone.id()) {
                continue;
            }

            const uint16_t tile_x = tile_coord(entity.target_x);
            const uint16_t tile_y = tile_coord(entity.target_y);
            if (zone.in_bounds(tile_x, tile_y)) {
                reserved.insert(TilePos(tile_x, tile_y));
            }
        }
    }
}

void Dungeon::reserve_next_portal_access(const Zone& zone, std::set<TilePos>& reserved) const {
    for (const EntitySpawn& entity: zone.entities()) {
        if (entity.kind != EntityKind::PORTAL || entity.label != PORTAL_NEXT_LABEL) {
            continue;
        }

        const TilePos portal_tile(tile_coord(entity.x), tile_coord(entity.y));
        reserved.insert(portal_tile);
        reserve_walkable_neighbors(zone, portal_tile, reserved);
    }
}

void Dungeon::reserve_walkable_neighbors(const Zone& zone, TilePos center,
                                         std::set<TilePos>& reserved) const {
    const int offset_x[4] = {0, 0, -1, 1};
    const int offset_y[4] = {-1, 1, 0, 0};

    for (int index = 0; index < 4; ++index) {
        const int x = static_cast<int>(center.x) + offset_x[index];
        const int y = static_cast<int>(center.y) + offset_y[index];
        if (x < 0 || y < 0 || x >= static_cast<int>(zone.width()) ||
            y >= static_cast<int>(zone.height())) {
            continue;
        }

        const uint16_t tile_x = static_cast<uint16_t>(x);
        const uint16_t tile_y = static_cast<uint16_t>(y);
        if (!zone.is_solid_at(tile_x, tile_y)) {
            reserved.insert(TilePos(tile_x, tile_y));
        }
    }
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
    // cppcheck-suppress useStlAlgorithm
    for (const Zone& zone: world_map.zones()) {
        // cppcheck-suppress useStlAlgorithm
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
        bool found_entrance_target = false;
        // cppcheck-suppress useStlAlgorithm
        for (const EntitySpawn& entity: current_zone->entities()) {
            if (entity.kind == EntityKind::PORTAL && entity.label == PORTAL_EXIT_LABEL &&
                // cppcheck-suppress useStlAlgorithm
                entity.target_zone == destination_zone->id()) {
                destination_pos = Position(entity.target_x, entity.target_y);
                found_entrance_target = true;
                break;
            }
        }
        if (!found_entrance_target) {
            // cppcheck-suppress useStlAlgorithm
            for (const Zone& zone: world_map.zones()) {
                // cppcheck-suppress useStlAlgorithm
                for (const EntitySpawn& entity: zone.entities()) {
                    if (entity.kind == EntityKind::PORTAL && entity.label == PORTAL_EXIT_LABEL &&
                        // cppcheck-suppress useStlAlgorithm
                        entity.target_zone == destination_zone->id()) {
                        destination_pos = Position(entity.target_x, entity.target_y);
                        found_entrance_target = true;
                        break;
                    }
                }
                if (found_entrance_target) {
                    break;
                }
            }
        }
    } else {
        bool found_exit = false;
        // cppcheck-suppress useStlAlgorithm
        for (const EntitySpawn& entity: destination_zone->entities()) {
            // cppcheck-suppress useStlAlgorithm
            if (entity.kind == EntityKind::PORTAL && entity.label == PORTAL_EXIT_LABEL) {
                destination_pos = Position(entity.x, entity.y + 1.0f);
                found_exit = true;
                break;
            }
        }
        if (!found_exit) {
            for (const Zone& zone: world_map.zones()) {
                for (const EntitySpawn& entity: zone.entities()) {
                    if (entity.kind == EntityKind::PORTAL &&
                        // cppcheck-suppress useStlAlgorithm
                        entity.target_zone == destination_zone->id()) {
                        destination_pos = Position(entity.target_x, entity.target_y);
                        found_exit = true;
                        break;
                    }
                }
                if (found_exit) {
                    break;
                }
            }
        }
    }

    player.set_zone_id(destination_zone->id());
    player.set_position(destination_pos);
    player.set_facing(Direction::DOWN);
    player.set_move_input(MoveInput{0, 0});
    player.set_portal_latched(true);
    return true;
}

const std::vector<Room>& Dungeon::get_rooms() const { return rooms; }

const MineralCatalog& Dungeon::get_catalog() const { return mineral_catalog; }

void Dungeon::collect_bodies(std::vector<const Body*>& out) const {
    for (const auto& room: rooms) {
        room.collect_enemy_bodies(out);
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
            room.advance_simulation(delta_time, *zone, players, obstacles, movement);
        }
    }
}

void Dungeon::fill_snapshot(WorldSnapshot& out, const std::set<uint16_t>& occupied_zones) const {
    for (const auto& room: rooms) {
        if (!occupied_zones.contains(room.get_zone_id())) {
            continue;
        }
        room.append_entities_to_snapshot(out);
    }
}
