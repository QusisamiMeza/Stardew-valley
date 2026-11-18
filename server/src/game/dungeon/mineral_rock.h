#ifndef MINERAL_ROCK_H
#define MINERAL_ROCK_H

#include <cstdint>
#include <random>

#include "../../../../common/protocol/messages/mineral_snapshot.h"
#include "../../../../common/protocol/protocol_enums.h"
#include "../utils/tile_pos.h"

#include "mineral_catalog.h"
#include "mineral_data.h"

class MineralRock {
public:
    MineralRock(uint32_t rock_id, ItemType type, TilePos pos, const MineralCatalog& catalog);
    ~MineralRock() = default;

    MineralRock(const MineralRock&) = default;
    MineralRock& operator=(const MineralRock&) = default;
    MineralRock(MineralRock&&) noexcept = default;
    MineralRock& operator=(MineralRock&&) noexcept = default;

    // Aplica un golpe con el pico.
    // Retorna el MineResult con los drops y eventos generados al destruirse.
    MineResult hit(uint8_t tool_power, const MineralCatalog& catalog, std::mt19937& gen);

    MineralSnapshot to_snapshot(uint16_t zone_id) const;

    uint32_t get_id() const;
    ItemType get_type() const;
    TilePos get_position() const;
    uint8_t get_hits_remaining() const;
    bool is_destroyed() const;

private:
    uint32_t rock_id;
    ItemType mineral_type;
    TilePos position;
    uint8_t hits_remaining;
    bool destroyed;

    MineResult resolve_destruction(const MineralData& data, std::mt19937& gen);
    bool check_probability(uint8_t chance_percent, std::mt19937& gen) const;
};

#endif  // MINERAL_ROCK_H
