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

    // Agrega la entrada y los niveles 1 a 10, con ids consecutivos desde first_id
    void create_dungeon(uint16_t first_id, uint16_t width, uint16_t height);

    // Crea en la celda un portal next o exit (según label) hacia la zona que corresponde.
    // La celda de llegada se completa al guardar. Lanza DungeonEditError si no se puede.
    void place_portal(Zone& zone, int row, int col, const std::string& label,
                      const std::string& asset_path);

    // Completa la celda de llegada de los portales next y exit de la mazmorra:
    // a un nivel, la celda de abajo de su exit; a la entrada, una celda libre junto a su next.
    // Si la zona destino no tiene ese portal, el destino queda como está (lo reporta el validador).
    void set_destination_cells();

    // En los niveles 1 a 10 los portales solo se crean con los assets next y exit; en el resto
    // de las zonas (incluida la entrada) también se puede usar "Crear Portal"
    bool can_create_portals_in(const Zone& zone) const;

private:
    Map& map;

    // Lanza DungeonEditError si la zona no puede tener ese portal
    void check_portal_placement(const Zone& zone, const std::string& label) const;

    // Nivel al que lleva un portal: exit y el next del último nivel van a la entrada
    uint8_t destination_level(const Zone& zone, const std::string& label) const;

    // Zona del nivel; lanza DungeonEditError si falta
    const Zone& find_level(uint8_t level) const;

    // Copia del portal de la zona con ese label, o nada si no lo tiene
    std::optional<EntitySpawn> find_portal_by_label(const Zone& zone, const std::string& label) const;

    // Completa la celda de llegada de los portales next y exit de la zona
    void set_zone_destination_cells(Zone& zone);

    // Copia de los portales next y exit de la zona
    std::vector<EntitySpawn> dungeon_portals(const Zone& zone) const;

    // Completa la celda de llegada de un portal. Como la zona no deja modificar sus entidades,
    // reemplaza el portal por la copia con la celda ya calculada.
    void set_destination_cell(Zone& zone, EntitySpawn portal);

    // La entidad es un portal next o exit
    bool is_dungeon_portal(const EntitySpawn& entity) const;

    // Celda de llegada a la zona, o nada si todavía no tiene el portal de referencia
    std::optional<std::pair<float, float>> arrival_cell(const Zone& zone) const;

    // Primera celda libre a distancia 1 del portal cuyas vecinas tampoco estén bloqueadas
    std::optional<std::pair<float, float>> free_cell_next_to(const Zone& zone,
                                                             const EntitySpawn& portal) const;

    // La celda es sólida o está fuera de la zona
    bool is_blocked(const Zone& zone, int x, int y) const;

    // La celda está en la zona, es transitable y no tiene entidades
    bool is_free_cell(const Zone& zone, int x, int y) const;
};

#endif  // DUNGEON_EDITOR_H
