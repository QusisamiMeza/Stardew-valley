#ifndef MINERAL_MANAGER_H
#define MINERAL_MANAGER_H

#include <cstdint>
#include <optional>
#include <random>
#include <vector>

#include "../game_event_log.h"
#include "../player.h"
#include "../utils/tile_pos.h"
#include "map/zone.h"
#include "mineral_catalog.h"
#include "mineral_rock.h"

struct RockHitResult {
    bool hit_occurred = false;
    std::optional<TilePos> orc_ambush_tile = std::nullopt;
};

class MineralManager {
public:
    MineralManager();
    ~MineralManager() = default;

    void spawn(Zone& zone, uint8_t room_level, const MineralCatalog& catalog, uint8_t count,
               std::vector<TilePos> candidates, std::mt19937& gen);

    void clear(Zone& zone);

    RockHitResult hit(Player& player, Zone& zone, TilePos tile,
                      const MineralCatalog& catalog, std::mt19937& gen,
                      GameEventLog& events, uint16_t energy_cost = 2);

    const std::vector<MineralRock>& get_rocks() const;

    MineralManager(const MineralManager&) = delete;
    MineralManager& operator=(const MineralManager&) = delete;

    MineralManager(MineralManager&&) noexcept = default;
    MineralManager& operator=(MineralManager&&) noexcept = default;

private:
    std::vector<MineralRock> rocks;
    uint32_t next_rock_id;

    MineralRock* find_rock_at(TilePos tile);
};

#endif  // MINERAL_MANAGER_H
