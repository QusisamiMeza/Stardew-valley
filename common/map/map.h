#ifndef MAP_H
#define MAP_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "entity_spawn.h"
#include "tile.h"
#include "zone.h"

// Representa el mapa completo del juego, compuesto por sus zonas y una paleta de celdas compartida.
class Map {
public:
    explicit Map(std::string name);

    Map(const Map&);
    Map& operator=(const Map&);
    ~Map() = default;

    // Retorna el nombre del mapa.
    const std::string& name() const;

    // Cambia el nombre del mapa.
    void set_name(const std::string& name);

    // Retorna la paleta de celdas compartida por todas las zonas.
    const std::vector<Tile>& palette() const;

    // Reemplaza la paleta del mapa y la actualiza en todas sus zonas.
    void set_palette(const std::vector<Tile>& palette);

    // Agrega o actualiza una celda en la paleta y retorna su índice.
    uint16_t add_tile(const Tile& def);

    // Retorna el índice de la celda según su ID, o -1 si no existe.
    int tile_index_of(const std::string& id) const;

    // Agrega una zona al mapa y le asigna la paleta compartida.
    void add_zone(const Zone& zone);

    // Retorna la lista de zonas del mapa.
    std::vector<Zone>& zones();
    const std::vector<Zone>& zones() const;

    // Busca una zona por su ID. Retorna nullptr si no existe.
    Zone* find_zone(uint16_t zone_id);
    const Zone* find_zone(uint16_t zone_id) const;

    // Retorna la zona asignada a la granja, o nullptr si no existe.
    const Zone* farm_zone() const;

    // Cantidad máxima de jugadores del mapa: uno por cada cama de la casa.
    std::size_t max_players() const;

private:
    std::string map_name;
    std::vector<Tile> map_palette;
    std::shared_ptr<std::vector<Tile>> palette_ref;
    std::vector<Zone> zone_list;

    // Sincroniza la referencia de la paleta con las zonas del mapa.
    void sync_zone_palettes();

    // Determina si un símbolo ya está asignado a otra celda o no puede usarse (no mide
    // GLYPH_WIDTH o es EMPTY_GLYPH).
    bool glyph_taken(const std::string& glyph, int ignore_index) const;

    // Busca un símbolo libre disponible para asignar: un par de caracteres de GLYPH_POOL.
    std::string free_glyph() const;
};

#endif  // MAP_H
