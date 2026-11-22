#ifndef DECORATION_H
#define DECORATION_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../../../common/map/zone.h"
#include "../../../../common/protocol/protocol_enums.h"
#include "../utils/body.h"
#include "../utils/tile_pos.h"

const std::size_t DECORATION_COUNT = 21;

enum class PlacementSurface : uint8_t {
    FLOOR_UNDERLAY = 0,
    FLOOR = 1,
    WALL = 2,
};

struct DecorationData {
    ItemType item;
    const char* name;
    const char* command_alias;
    uint32_t default_price;
    bool in_house;
    bool in_farm;
    bool in_barn;
    PlacementSurface surface;
    uint8_t footprint_w;
    uint8_t footprint_h;
    bool is_solid;

    bool allows_zone(ZoneType zone_type) const {
        switch (zone_type) {
            case ZoneType::HOUSE:
                return in_house;
            case ZoneType::FARM:
                return in_farm;
            case ZoneType::BARN:
                return in_barn;
            default:
                return false;
        }
    }
};

const std::array<DecorationData, DECORATION_COUNT>& all_decorations();
const DecorationData* decoration_by_item(ItemType item);
bool is_decoration(ItemType item);

// Decoracion colocada por un jugador en la cabaña, patio o granero.
// Como Chest, vive en Farm sin modificar el .toml de la Zone.
class PlacedDecoration {
public:
    PlacedDecoration(uint32_t id, TilePos anchor, uint16_t zone_id, const DecorationData& data);

    uint32_t get_id() const { return id; }
    TilePos get_anchor() const { return anchor; }
    uint16_t get_zone_id() const { return zone_id; }
    ItemType get_item() const { return item; }
    PlacementSurface get_surface() const { return surface; }
    uint8_t get_footprint_w() const { return footprint_w; }
    uint8_t get_footprint_h() const { return footprint_h; }
    bool is_solid() const { return solid; }

    bool covers(uint16_t target_zone_id, TilePos cell) const;
    bool overlaps(uint16_t target_zone_id, TilePos other_anchor, uint8_t other_w,
                  uint8_t other_h) const;

    void collect_bodies(std::vector<const Body*>& out) const;

private:
    uint32_t id;
    TilePos anchor;
    uint16_t zone_id;
    ItemType item;
    PlacementSurface surface;
    uint8_t footprint_w;
    uint8_t footprint_h;
    bool solid;
    std::vector<Body> bodies;
};

#endif  // DECORATION_H
