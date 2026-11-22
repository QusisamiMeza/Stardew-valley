#include "trap_rules.h"

#include <cmath>
#include <map>

#include "entity_spawn.h"

const std::map<std::string, std::pair<int, int>> FLAME_OFFSETS = {
        {TRAP_FLAMETHROWER_UP_LABEL, {0, -1}},
        {TRAP_FLAMETHROWER_DOWN_LABEL, {0, 1}},
        {TRAP_FLAMETHROWER_LEFT_LABEL, {-1, 0}},
        {TRAP_FLAMETHROWER_RIGHT_LABEL, {1, 0}},
};

TrapRules::TrapRules(const Map& map, const Zone& zone): zone(zone) {
    reserve_portal_arrivals(map);
    reserve_next_portal_access();
}

std::optional<std::pair<int, int>> TrapRules::flame_target(int x, int y,
                                                           const std::string& label) const {
    const auto it = FLAME_OFFSETS.find(label);
    if (it == FLAME_OFFSETS.end()) {
        return std::nullopt;
    }
    return std::pair{x + it->second.first, y + it->second.second};
}

bool TrapRules::is_reserved(int x, int y) const { return reserved_cells.contains({x, y}); }

bool TrapRules::is_valid_flame_target(int x, int y) const {
    if (x < 0 || y < 0 || !zone.in_bounds(uint16_t(x), uint16_t(y))) {
        return false;
    }
    return !zone.is_solid_at(uint16_t(x), uint16_t(y)) && !is_reserved(x, y) &&
           !has_entity_blocking_flame(x, y);
}

void TrapRules::reserve_portal_arrivals(const Map& map) {
    for (const Zone& source: map.zones()) {
        for (const EntitySpawn& entity: source.entities()) {
            if (entity.kind == EntityKind::PORTAL && entity.target_zone == zone.id()) {
                reserved_cells.insert(
                        {int(std::floor(entity.target_x)), int(std::floor(entity.target_y))});
            }
        }
    }
}

void TrapRules::reserve_next_portal_access() {
    const EntitySpawn* next = zone.find_entity_by_label(EntityKind::PORTAL, PORTAL_NEXT_LABEL);
    if (next == nullptr) {
        return;
    }

    const int x = int(std::floor(next->x));
    const int y = int(std::floor(next->y));
    reserved_cells.insert({x, y});
    for (const auto& [dx, dy]:
         {std::pair{0, -1}, std::pair{0, 1}, std::pair{-1, 0}, std::pair{1, 0}}) {
        const int neighbor_x = x + dx;
        const int neighbor_y = y + dy;
        if (neighbor_x >= 0 && neighbor_y >= 0 &&
            zone.in_bounds(uint16_t(neighbor_x), uint16_t(neighbor_y)) &&
            !zone.is_solid_at(uint16_t(neighbor_x), uint16_t(neighbor_y))) {
            reserved_cells.insert({neighbor_x, neighbor_y});
        }
    }
}

bool TrapRules::has_entity_blocking_flame(int x, int y) const {
    for (EntityKind kind: {EntityKind::PORTAL, EntityKind::CHEST, EntityKind::SPAWN_POINT}) {
        if (zone.find_entity_at(kind, uint16_t(x), uint16_t(y)) != nullptr) {
            return true;
        }
    }

    return false;
}
