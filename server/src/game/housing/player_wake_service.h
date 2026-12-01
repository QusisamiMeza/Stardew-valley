#ifndef PLAYER_WAKE_SERVICE_H
#define PLAYER_WAKE_SERVICE_H

#include <cstdint>

#include "../utils/position.h"

class Bed;
class Map;
class Player;
class Zone;

class PlayerWakeService {
public:
    PlayerWakeService() = default;

    const Zone* find_house_zone(const Map& world_map) const;

    Position spawn_point_in(const Zone& zone) const;

    void start_new_day(Player& player_ref, const Map& world_map, const Bed* own_bed) const;

private:
    bool slept_in_bed(const Player& player_ref, const Bed* own_bed) const;

    void wake_at(Player& player_ref, uint16_t zone_id, Position position) const;

    void wake_without_bed(Player& player_ref, const Map& world_map) const;
};

#endif  // PLAYER_WAKE_SERVICE_H
