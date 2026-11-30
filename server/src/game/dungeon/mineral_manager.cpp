#include "mineral_manager.h"

#include <algorithm>
#include <random>
#include <utility>

MineralManager::MineralManager(): rocks(), next_rock_id(1) {}

void MineralManager::spawn(Zone& zone, uint8_t room_level, const MineralCatalog& catalog,
                           uint8_t count, std::vector<TilePos> candidates, std::mt19937& gen) {
    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    clear(zone);

    const std::vector<ItemType> available = catalog.available_types_for_room(room_level);
    if (available.empty() || candidates.empty()) {
        return;
    }

    // Cada tipo sale segun su peso del catalogo (el carbon mucho mas que el oro).
    // El peso va en la misma posicion que su tipo, asi que el orden no importa.
    std::vector<uint32_t> weights;
    weights.reserve(available.size());
    uint32_t total_weight = 0;
    for (const ItemType type: available) {
        const auto data = catalog.get_data(type);
        const uint32_t weight = data.has_value() ? data->spawn_weight : 0;
        weights.push_back(weight);
        total_weight += weight;
    }
    if (total_weight == 0) {
        return;
    }

    std::shuffle(candidates.begin(), candidates.end(), gen);

    const std::size_t spawn_total = std::min(static_cast<std::size_t>(count), candidates.size());

    int rock_tile_idx = zone.tile_index_of_asset_path("farm/objects/rock.png");
    if (rock_tile_idx == -1) {
        rock_tile_idx = zone.tile_index_of("rock");
    }

    std::discrete_distribution<std::size_t> type_dist(weights.begin(), weights.end());

    for (std::size_t i = 0; i < spawn_total; ++i) {
        const TilePos pos = candidates[i];
        const ItemType chosen_type = available[type_dist(gen)];

        rocks.emplace_back(next_rock_id++, chosen_type, pos, catalog);

        if (rock_tile_idx != -1) {
            zone.set_tile(pos.x, pos.y, TileLayer::FOREGROUND,
                          static_cast<uint16_t>(rock_tile_idx));
        }
    }
}

void MineralManager::clear(Zone& zone) {
    for (const auto& rock: rocks) {
        if (!rock.is_destroyed()) {
            zone.clear_tile(rock.get_position().x, rock.get_position().y, TileLayer::FOREGROUND);
        }
    }
    rocks.clear();
}

RockHitResult MineralManager::hit(Player& player, Zone& zone, TilePos tile,
                                  const MineralCatalog& catalog, std::mt19937& gen,
                                  GameEventLog& events, uint16_t energy_cost) {
    MineralRock* rock = find_rock_at(tile);
    if (rock == nullptr) {
        return RockHitResult{false, std::nullopt};
    }

    player.spend_energy(energy_cost);

    const MineResult result = rock->hit(1, catalog, gen);
    if (result.rock_destroyed) {
        zone.clear_tile(tile.x, tile.y, TileLayer::FOREGROUND);

        if (result.dropped_item != ItemType::NONE && result.quantity > 0) {
            player.add_item(result.dropped_item, result.quantity);
        }
    }

    RockHitResult out;
    out.hit_occurred = true;

    if (result.triggered_orc_ambush) {
        out.orc_ambush_tile = tile;
    }

    const GameEventType event_type =
            result.rock_destroyed ? GameEventType::ROCK_BROKEN : GameEventType::ROCK_HIT;
    events.record(GameEvent{.type = event_type,
                            .actor_id = player.get_id(),
                            .zone_id = zone.id(),
                            .tile_x = tile.x,
                            .tile_y = tile.y});

    return out;
}

MineralRock* MineralManager::find_rock_at(TilePos tile) {
    for (auto& rock: rocks) {
        // cppcheck-suppress useStlAlgorithm
        if (!rock.is_destroyed() && rock.get_position() == tile) {
            return &rock;
        }
    }
    return nullptr;
}

const std::vector<MineralRock>& MineralManager::get_rocks() const { return rocks; }
