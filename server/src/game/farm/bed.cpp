#include "bed.h"

#include <utility>

Bed::Bed(std::string owner, TilePos origin, uint16_t zone_id, uint32_t object_id):
        owner(std::move(owner)), origin(origin), zone_id(zone_id), object_id(object_id) {}

bool Bed::covers(uint16_t tile_zone_id, TilePos tile) const {
    return overlaps(tile_zone_id, tile, 1, 1);
}

bool Bed::overlaps(uint16_t other_zone_id, TilePos other_origin, uint16_t other_width,
                   uint16_t other_height) const {
    if (zone_id != other_zone_id) {
        return false;
    }
    const bool overlaps_x =
            other_origin.x < origin.x + BED_WIDTH && origin.x < other_origin.x + other_width;
    const bool overlaps_y =
            other_origin.y < origin.y + BED_HEIGHT && origin.y < other_origin.y + other_height;
    return overlaps_x && overlaps_y;
}

bool Bed::belongs_to(const std::string& player_name) const { return owner == player_name; }

Position Bed::wake_position() const {
    const float center_x = static_cast<float>(origin.x) + static_cast<float>(BED_WIDTH) / 2.0f;
    const float bottom_row_y = static_cast<float>(origin.y + BED_HEIGHT - 1) + 0.5f;
    return Position(center_x, bottom_row_y);
}

const std::string& Bed::get_owner() const { return owner; }

TilePos Bed::get_origin() const { return origin; }

uint16_t Bed::get_zone_id() const { return zone_id; }

uint32_t Bed::get_object_id() const { return object_id; }
