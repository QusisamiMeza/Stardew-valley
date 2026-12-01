#include "model/dungeon_editor.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

DungeonEditor::DungeonEditor(Map& map): map(map) {}

void DungeonEditor::create_dungeon(uint16_t first_id, uint16_t width, uint16_t height) {
    uint16_t id = first_id;
    for (uint8_t level = DUNGEON_ENTRANCE_LEVEL; level <= DUNGEON_LAST_LEVEL; ++level) {
        map.add_zone(Zone(id++, ZoneType::DUNGEON, level, width, height));
    }
}

void DungeonEditor::place_portal(Zone& zone, int row, int col, const std::string& label,
                                 const std::string& asset_path) {
    check_portal_placement(zone, label);
    const Zone& target = find_level(destination_level(zone, label));

    zone.add_entity(EntitySpawn{EntityKind::PORTAL, col + 0.5f, row + 0.5f, target.id(), 0.0f, 0.0f,
                                label, asset_path});
}

void DungeonEditor::check_portal_placement(const Zone& zone, const std::string& label) const {
    if (label == PORTAL_EXIT_LABEL && zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL) {
        throw DungeonEditError("La entrada no tiene exit: su salida al pueblo se crea con "
                               "\"Crear Portal\".");
    }

    if (find_portal_by_label(zone, label)) {
        throw DungeonEditError("Este nivel ya tiene un portal " + label + ".");
    }
}

uint8_t DungeonEditor::destination_level(const Zone& zone, const std::string& label) const {
    const uint8_t level = zone.dungeon_level();
    if (label == PORTAL_EXIT_LABEL || level == DUNGEON_LAST_LEVEL) {
        return DUNGEON_ENTRANCE_LEVEL;
    }

    return uint8_t(level + 1);
}

const Zone& DungeonEditor::find_level(uint8_t level) const {
    const std::vector<Zone>& zones = map.zones();
    const auto it = std::find_if(zones.begin(), zones.end(), [level](const Zone& zone) {
        return zone.type() == ZoneType::DUNGEON && zone.dungeon_level() == level;
    });

    if (it == zones.end()) {
        throw DungeonEditError("Falta el nivel " + std::to_string(level) +
                               " de la mazmorra al que lleva el portal.");
    }

    return *it;
}

std::optional<EntitySpawn> DungeonEditor::find_portal_by_label(const Zone& zone,
                                                               const std::string& label) const {
    for (const EntitySpawn& entity: zone.entities()) {
        // cppcheck-suppress useStlAlgorithm
        if (entity.kind == EntityKind::PORTAL && entity.label == label) {
            return entity;
        }
    }

    return std::nullopt;
}

bool DungeonEditor::can_create_portals_in(const Zone& zone) const {
    return zone.type() != ZoneType::DUNGEON || zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL;
}

void DungeonEditor::set_destination_cells() {
    for (Zone& zone: map.zones()) {
        if (zone.type() == ZoneType::DUNGEON) {
            set_zone_destination_cells(zone);
        }
    }
}

void DungeonEditor::set_zone_destination_cells(Zone& zone) {
    for (const EntitySpawn& portal: dungeon_portals(zone)) {
        set_destination_cell(zone, portal);
    }
}

std::vector<EntitySpawn> DungeonEditor::dungeon_portals(const Zone& zone) const {
    std::vector<EntitySpawn> portals;
    const std::vector<EntitySpawn>& entities = zone.entities();
    std::copy_if(entities.begin(), entities.end(), std::back_inserter(portals),
                 [this](const EntitySpawn& entity) { return is_dungeon_portal(entity); });

    return portals;
}

void DungeonEditor::set_destination_cell(Zone& zone, EntitySpawn portal) {
    const Zone* target = map.find_zone(portal.target_zone);
    const auto arrival = target ? arrival_cell(*target) : std::nullopt;

    if (!arrival) {
        return;
    }

    zone.remove_entity_at(EntityKind::PORTAL, uint16_t(std::floor(portal.x)),
                          uint16_t(std::floor(portal.y)));
    portal.target_x = arrival->first;
    portal.target_y = arrival->second;
    zone.add_entity(portal);
}

bool DungeonEditor::is_dungeon_portal(const EntitySpawn& entity) const {
    return entity.kind == EntityKind::PORTAL &&
           (entity.label == PORTAL_NEXT_LABEL || entity.label == PORTAL_EXIT_LABEL);
}

std::optional<std::pair<float, float>> DungeonEditor::arrival_cell(const Zone& zone) const {
    if (zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL) {
        const std::optional<EntitySpawn> next = find_portal_by_label(zone, PORTAL_NEXT_LABEL);
        return next ? free_cell_next_to(zone, *next) : std::nullopt;
    }

    const std::optional<EntitySpawn> exit = find_portal_by_label(zone, PORTAL_EXIT_LABEL);
    if (!exit) {
        return std::nullopt;
    }

    return std::make_pair(exit->x, exit->y + 1.0f);  // la celda de abajo
}

std::optional<std::pair<float, float>> DungeonEditor::free_cell_next_to(
        const Zone& zone, const EntitySpawn& portal) const {
    const std::vector<std::pair<int, int>> offsets = {{0, 1},  {0, -1}, {-1, 0},  {1, 0},
                                                      {-1, 1}, {1, 1},  {-1, -1}, {1, -1}};
    const int portal_x = int(std::floor(portal.x));
    const int portal_y = int(std::floor(portal.y));

    for (const auto& [dx, dy]: offsets) {
        const int x = portal_x + dx;
        const int y = portal_y + dy;
        const bool neighbours_free = !is_blocked(zone, x + 1, y) && !is_blocked(zone, x - 1, y) &&
                                     !is_blocked(zone, x, y + 1) && !is_blocked(zone, x, y - 1);
        if (is_free_cell(zone, x, y) && neighbours_free) {
            return std::make_pair(x + 0.5f, y + 0.5f);
        }
    }

    return std::nullopt;
}

bool DungeonEditor::is_blocked(const Zone& zone, int x, int y) const {
    return x < 0 || y < 0 || zone.is_solid_at(uint16_t(x), uint16_t(y));
}

bool DungeonEditor::is_free_cell(const Zone& zone, int x, int y) const {
    if (is_blocked(zone, x, y)) {
        return false;
    }

    // cppcheck-suppress useStlAlgorithm
    for (const EntitySpawn& entity: zone.entities()) {
        if (int(std::floor(entity.x)) == x && int(std::floor(entity.y)) == y) {
            return false;
        }
    }

    return true;
}
