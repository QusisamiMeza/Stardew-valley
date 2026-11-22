#include "decoration_system.h"

#include "../utils/interaction.h"

bool DecorationSystem::place(Farm& farm, Player& player_ref, const PlayerRegistry& players,
                             const Zone& zone, TilePos anchor, ItemType item) const {
    if (player_ref.get_current_tool() != item) {
        return false;
    }

    const DecorationData* data = decoration_by_item(item);
    if (data == nullptr || !can_place(farm, zone, anchor, *data, &players)) {
        return false;
    }

    if (!farm.place_decoration(anchor, zone.id(), *data)) {
        return false;
    }

    player_ref.consume_equipped();
    return true;
}

bool DecorationSystem::pickup(Farm& farm, Player& player_ref, const Zone& zone,
                              TilePos tile) const {
    const PlacedDecoration* deco = farm.decoration_at(zone.id(), tile);
    if (deco == nullptr) {
        return false;
    }

    // No se puede sacar una alfombra si alguna celda de su huella tiene un mueble o cofre encima.
    if (deco->get_surface() == PlacementSurface::FLOOR_UNDERLAY) {
        const TilePos anchor = deco->get_anchor();
        for (uint8_t dy = 0; dy < deco->get_footprint_h(); ++dy) {
            for (uint8_t dx = 0; dx < deco->get_footprint_w(); ++dx) {
                const TilePos cell(static_cast<uint16_t>(anchor.x + dx),
                                   static_cast<uint16_t>(anchor.y + dy));
                if (farm.chest_at(zone.id(), cell) != nullptr ||
                    farm.has_decoration_at(zone.id(), cell, PlacementSurface::FLOOR)) {
                    return false;
                }
            }
        }
    }

    const ItemType item = deco->get_item();
    if (player_ref.available_space_for(item, 0) == 0) {
        return false;
    }

    const std::optional<ItemType> removed = farm.remove_decoration_at(zone.id(), tile);
    if (!removed.has_value()) {
        return false;
    }

    player_ref.add_item(*removed, 1, 0);
    return true;
}

bool DecorationSystem::can_place(const Farm& farm, const Zone& zone, TilePos anchor,
                                 const DecorationData& data, const PlayerRegistry* players) const {
    if (!data.allows_zone(zone.type())) {
        return false;
    }

    for (uint8_t dy = 0; dy < data.footprint_h; ++dy) {
        for (uint8_t dx = 0; dx < data.footprint_w; ++dx) {
            const uint32_t cx = static_cast<uint32_t>(anchor.x) + dx;
            const uint32_t cy = static_cast<uint32_t>(anchor.y) + dy;
            if (cx >= zone.width() || cy >= zone.height()) {
                return false;
            }

            const TilePos cell(static_cast<uint16_t>(cx), static_cast<uint16_t>(cy));
            if (data.surface == PlacementSurface::WALL) {
                if (!can_place_wall_cell(farm, zone, cell)) {
                    return false;
                }
            } else {
                if (!can_place_floor_cell(farm, players, zone, cell, data.surface, data.is_solid)) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool DecorationSystem::can_place_floor_cell(const Farm& farm, const PlayerRegistry* players,
                                            const Zone& zone, TilePos cell,
                                            PlacementSurface surface, bool solid) const {
    if (zone.is_solid_at(cell.x, cell.y) || zone.is_occupied_at(cell.x, cell.y)) {
        return false;
    }

    if (zone.find_entity_at(EntityKind::PORTAL, cell.x, cell.y) != nullptr ||
        zone.find_entity_at(EntityKind::BED, cell.x, cell.y) != nullptr) {
        return false;
    }

    if (zone.type() == ZoneType::FARM && farm.is_tilled(cell)) {
        return false;
    }

    if (farm.chest_at(zone.id(), cell) != nullptr ||
        farm.has_decoration_at(zone.id(), cell, surface)) {
        return false;
    }

    // Una alfombra no se mete debajo de un mueble ya colocado.
    if (surface == PlacementSurface::FLOOR_UNDERLAY &&
        farm.has_decoration_at(zone.id(), cell, PlacementSurface::FLOOR)) {
        return false;
    }

    if (solid) {
        if (farm.is_protected_cell(zone, cell)) {
            return false;
        }
        if (farm.has_animal_at(zone.id(), cell)) {
            return false;
        }
        if (players != nullptr) {
            for (const auto& [id, other]: players->all()) {
                // cppcheck-suppress useStlAlgorithm
                if (other.zone_id() == zone.id() &&
                    interaction::touches_tile(other.get_body(), cell)) {
                    return false;
                }
            }
        }
    }

    return true;
}

bool DecorationSystem::can_place_wall_cell(const Farm& farm, const Zone& zone, TilePos cell) const {
    if (!zone.has_tile_at(cell.x, cell.y, TileLayer::WALL)) {
        return false;
    }
    if (zone.find_entity_at(EntityKind::PORTAL, cell.x, cell.y) != nullptr) {
        return false;
    }
    if (farm.has_decoration_at(zone.id(), cell)) {
        return false;
    }
    return true;
}
