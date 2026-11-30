#ifndef DUNGEON_EDITOR_H
#define DUNGEON_EDITOR_H

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "map/map.h"

class DungeonEditError: public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class DungeonEditor {
public:
    explicit DungeonEditor(Map& map);

    void create_dungeon(uint16_t first_id, uint16_t width, uint16_t height);

    // Crea en la celda un portal next o exit (según label) hacia la zona que corresponde.
    // La celda de llegada se completa al guardar. Lanza DungeonEditError si no se puede.
    void place_portal(Zone& zone, int row, int col, const std::string& label,
                      const std::string& asset_path);

    // Completa la celda de llegada de los portales next y exit de la mazmorra
    // a un nivel, la celda de abajo de su exit; a la entrada, una celda libre junto a su next.
    void set_destination_cells();

    bool can_create_portals_in(const Zone& zone) const;

private:
    Map& map;

    void check_portal_placement(const Zone& zone, const std::string& label) const;

    uint8_t destination_level(const Zone& zone, const std::string& label) const;
    const Zone& find_level(uint8_t level) const;

    std::optional<EntitySpawn> find_portal_by_label(const Zone& zone,
                                                    const std::string& label) const;

    void set_zone_destination_cells(Zone& zone);

    std::vector<EntitySpawn> dungeon_portals(const Zone& zone) const;

    void set_destination_cell(Zone& zone, EntitySpawn portal);

    bool is_dungeon_portal(const EntitySpawn& entity) const;

    std::optional<std::pair<float, float>> arrival_cell(const Zone& zone) const;

    std::optional<std::pair<float, float>> free_cell_next_to(const Zone& zone,
                                                             const EntitySpawn& portal) const;

    bool is_blocked(const Zone& zone, int x, int y) const;

    bool is_free_cell(const Zone& zone, int x, int y) const;
};

#endif  // DUNGEON_EDITOR_H
