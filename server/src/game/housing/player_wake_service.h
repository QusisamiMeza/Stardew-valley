#ifndef PLAYER_WAKE_SERVICE_H
#define PLAYER_WAKE_SERVICE_H

#include <cstdint>
#include <optional>

#include "../utils/position.h"

class BedManager;
class Map;
class Player;
class Zone;

class PlayerWakeService {
public:
    PlayerWakeService() = default;

    const Zone* find_house_zone(const Map& world_map) const;

    Position spawn_point_in(const Zone& zone) const;

    void wake_in_house(Player& player_ref, const Zone& house_zone, const BedManager& bed_manager,
                       std::optional<uint16_t> bed_slot) const;

    void start_new_day(Player& player_ref, const Zone* house_zone,
                       const BedManager& bed_manager) const;

private:
    bool slept_in_bed(const Player& player_ref, const Zone* house_zone,
                      const BedManager& bed_manager) const;

    void restore_vitality(Player& player_ref, const Zone* house_zone,
                          const BedManager& bed_manager) const;
};

#endif  // PLAYER_WAKE_SERVICE_H
