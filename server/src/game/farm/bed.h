#ifndef BED_H
#define BED_H

#include <cstdint>
#include <string>

#include "../../../../common/map/zone.h"
#include "../utils/position.h"
#include "../utils/tile_pos.h"

const uint16_t BED_WIDTH = 2;
const uint16_t BED_HEIGHT = 3;

inline bool can_hold_bed(const Zone& zone, TilePos origin) {
    if (origin.x + BED_WIDTH > zone.width() || origin.y + BED_HEIGHT > zone.height()) {
        return false;
    }
    for (uint16_t y = origin.y; y < origin.y + BED_HEIGHT; ++y) {
        for (uint16_t x = origin.x; x < origin.x + BED_WIDTH; ++x) {
            if (zone.is_solid_at(x, y) || zone.is_occupied_at(x, y) ||
                zone.find_entity_at(EntityKind::PORTAL, x, y) != nullptr ||
                zone.find_entity_at(EntityKind::NPC, x, y) != nullptr) {
                return false;
            }
        }
    }
    return true;
}

class Bed {
public:
    Bed(std::string owner, TilePos origin, uint16_t zone_id, uint32_t object_id);

    bool covers(uint16_t tile_zone_id, TilePos tile) const;

    bool overlaps(uint16_t other_zone_id, TilePos other_origin, uint16_t other_width,
                  uint16_t other_height) const;

    bool belongs_to(const std::string& player_name) const;

    Position wake_position() const;

    const std::string& get_owner() const;
    TilePos get_origin() const;
    uint16_t get_zone_id() const;
    uint32_t get_object_id() const;

private:
    std::string owner;
    TilePos origin;
    uint16_t zone_id;
    uint32_t object_id;
};

#endif  // BED_H
