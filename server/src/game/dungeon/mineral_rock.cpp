#include "mineral_rock.h"

#include <random>

MineralRock::MineralRock(uint32_t rock_id, ItemType type, TilePos pos,
                         const MineralCatalog& catalog):
        rock_id(rock_id), mineral_type(type), position(pos), hits_remaining(1), destroyed(false) {
    const auto data_opt = catalog.get_data(type);
    if (data_opt.has_value()) {
        hits_remaining = data_opt->hits_required;
    }
}

uint32_t MineralRock::get_id() const { return rock_id; }

MineralSnapshot MineralRock::to_snapshot(uint16_t zone_id) const {
    MineralSnapshot snapshot;
    snapshot.rock_id = rock_id;
    snapshot.zone_id = zone_id;
    snapshot.mineral_type = mineral_type;
    snapshot.pos_x = static_cast<float>(position.x);
    snapshot.pos_y = static_cast<float>(position.y);
    snapshot.hits_remaining = hits_remaining;
    return snapshot;
}

ItemType MineralRock::get_type() const { return mineral_type; }

TilePos MineralRock::get_position() const { return position; }

uint8_t MineralRock::get_hits_remaining() const { return hits_remaining; }

bool MineralRock::is_destroyed() const { return destroyed; }

bool MineralRock::check_probability(uint8_t chance_percent, std::mt19937& gen) const {
    if (chance_percent == 0) {
        return false;
    }

    std::uniform_int_distribution<int> dist(1, 100);
    return dist(gen) <= static_cast<int>(chance_percent);
}

MineResult MineralRock::resolve_destruction(const MineralData& data, std::mt19937& gen) {
    destroyed = true;
    MineResult result;
    result.rock_destroyed = true;

    // Verificación de Lapislázuli: 15% de romperse sin producto
    if (check_probability(data.break_chance_percent, gen)) {
        result.dropped_item = ItemType::NONE;
        result.quantity = 0;
    } else {
        result.dropped_item = data.type;
        result.quantity = 1;
    }

    // Verificación de Plata: 10% de alertar manada de orcos
    result.triggered_orc_ambush = check_probability(data.orc_ambush_percent, gen);

    return result;
}

MineResult MineralRock::hit(uint8_t tool_power, const MineralCatalog& catalog, std::mt19937& gen) {
    if (destroyed) {
        return MineResult{};
    }

    const auto data_opt = catalog.get_data(mineral_type);
    if (!data_opt.has_value()) {
        destroyed = true;
        return MineResult{true, ItemType::NONE, 0, false};
    }

    if (tool_power >= hits_remaining) {
        hits_remaining = 0;
        return resolve_destruction(*data_opt, gen);
    }

    hits_remaining = static_cast<uint8_t>(hits_remaining - tool_power);
    return MineResult{};
}
