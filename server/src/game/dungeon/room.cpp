#include "room.h"

#include <algorithm>
#include <random>

Room::Room(uint16_t zone_id, uint8_t room_level)
    : zone_id(zone_id),
      room_level(room_level),
      next_rock_id(1),
      rocks(),
      enemy_spawn_hints(),
      chests() {}

uint16_t Room::get_zone_id() const {
    return zone_id;
}

uint8_t Room::get_level() const {
    return room_level;
}

void Room::load_editor_hints(const Zone& zone) {
    enemy_spawn_hints.clear();
    chests.clear();

    for (const auto& entity : zone.entities()) {
        const TilePos pos{static_cast<uint16_t>(entity.x), static_cast<uint16_t>(entity.y)};
        if (entity.label == "enemy_spawn" || entity.kind == EntityKind::SPAWN_POINT) {
            enemy_spawn_hints.push_back(pos);
        } else if (entity.label == "chest") {
            chests.push_back(DungeonChest{pos, 100, false});
        }
    }
}

bool Room::is_tile_occupied(TilePos tile) const {
    for (const auto& rock : rocks) {
        if (!rock.is_destroyed() && rock.get_position() == tile) {
            return true;
        }
    }

    for (const auto& chest : chests) {
        if (chest.position == tile) {
            return true;
        }
    }

    return false;
}

std::vector<TilePos> Room::collect_walkable_tiles(const Zone& zone) const {
    std::vector<TilePos> candidates;

    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            if (zone.is_solid_at(x, y)) {
                continue;
            }

            const TilePos pos{x, y};
            if (is_tile_occupied(pos)) {
                continue;
            }

            bool has_portal = false;
            for (const auto& entity : zone.entities()) {
                if (entity.kind == EntityKind::PORTAL &&
                    static_cast<uint16_t>(entity.x) == x &&
                    static_cast<uint16_t>(entity.y) == y) {
                    has_portal = true;
                    break;
                }
            }

            if (has_portal) {
                continue;
            }

            candidates.push_back(pos);
        }
    }

    return candidates;
}

void Room::spawn_minerals(Zone& zone, const MineralCatalog& catalog, uint8_t count) {
    const std::vector<ItemType> available = catalog.available_types_for_room(room_level);
    if (available.empty()) {
        return;
    }

    std::vector<TilePos> candidates = collect_walkable_tiles(zone);
    if (candidates.empty()) {
        return;
    }

    std::random_device rd;
    std::mt19937 gen(rd());
    std::shuffle(candidates.begin(), candidates.end(), gen);

    const std::size_t spawn_total = std::min(static_cast<std::size_t>(count), candidates.size());
    const int rock_tile_idx = zone.tile_index_of("rock");

    std::uniform_int_distribution<std::size_t> type_dist(0, available.size() - 1);

    for (std::size_t i = 0; i < spawn_total; ++i) {
        const TilePos pos = candidates[i];
        const ItemType chosen_type = available[type_dist(gen)];

        rocks.emplace_back(next_rock_id++, chosen_type, pos, catalog);

        if (rock_tile_idx != -1) {
            zone.set_tile(pos.x, pos.y, TileLayer::FOREGROUND, static_cast<uint16_t>(rock_tile_idx));
        }
    }
}

MineralRock* Room::find_rock_at(TilePos tile) {
    for (auto& rock : rocks) {
        if (!rock.is_destroyed() && rock.get_position() == tile) {
            return &rock;
        }
    }
    return nullptr;
}

DungeonChest* Room::find_chest_at(TilePos tile) {
    for (auto& chest : chests) {
        if (chest.position == tile) {
            return &chest;
        }
    }
    return nullptr;
}

bool Room::hit_rock(Player& player, Zone& zone, TilePos tile, const MineralCatalog& catalog,
                    uint16_t energy_cost) {
    MineralRock* rock = find_rock_at(tile);
    if (rock == nullptr) {
        return false;
    }

    player.spend_energy(energy_cost);

    const MineResult result = rock->hit(1, catalog);
    if (result.rock_destroyed) {
        zone.clear_tile(tile.x, tile.y, TileLayer::FOREGROUND);

        if (result.dropped_item != ItemType::NONE && result.quantity > 0) {
            player.add_item(result.dropped_item, result.quantity);
        }
    }

    return true;
}

bool Room::open_chest(Player& player, TilePos tile) {
    DungeonChest* chest = find_chest_at(tile);
    if (chest == nullptr || chest->opened) {
        return false;
    }

    chest->opened = true;
    player.add_gold(chest->gold_reward);
    return true;
}

void Room::clear_minerals(Zone& zone) {
    for (const auto& rock : rocks) {
        if (!rock.is_destroyed()) {
            zone.clear_tile(rock.get_position().x, rock.get_position().y, TileLayer::FOREGROUND);
        }
    }
    rocks.clear();
}

void Room::spawn_enemies(Zone& /*zone*/) {
    // TODO: Integrar con el modulo de enemigos utilizando enemy_spawn_hints
}

const std::vector<MineralRock>& Room::get_rocks() const {
    return rocks;
}

const std::vector<TilePos>& Room::get_enemy_spawn_hints() const {
    return enemy_spawn_hints;
}

const std::vector<DungeonChest>& Room::get_chests() const {
    return chests;
}

