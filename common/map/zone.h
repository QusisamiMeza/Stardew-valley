#ifndef ZONE_H
#define ZONE_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "entity_spawn.h"
#include "tile.h"

// Zonas (escenas) de un mapa.
enum class ZoneType : uint8_t {
    FARM = 0,
    TOWN,
    DUNGEON,
};

// Conversiones enum <-> string para el .toml.
const char* zone_type_name(ZoneType type);
bool zone_type_from_name(const std::string& name, ZoneType& type);

// Zona = escena independiente con su propia grilla de celdas.
// Cada celda de la grilla guarda el indice de su tipo de celda dentro de la
// paleta compartida del mapa: la solidez y el asset son del tipo de celda, no
// de la celda.
class Zone {
public:
    Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height);

    // Zona con paleta compartida (fuente de verdad del mapa).
    Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height,
         std::shared_ptr<const std::vector<Tile>> palette_ref);

    uint16_t id() const;
    ZoneType type() const;
    uint8_t dungeon_level() const;
    uint16_t width() const;
    uint16_t height() const;

    // Paleta de tipos de celda de la zona: indice de celda -> Tile.
    const std::vector<Tile>& palette() const;

    // Actualiza la paleta de la zona con una nueva lista de tipos de celda.
    // Para no romper la grilla, las celdas existentes deben conservar su índice
    // (los tipos nuevos solo deben agregarse al final).
    void set_palette(const std::vector<Tile>& palette);
    void set_palette_ref(std::shared_ptr<const std::vector<Tile>> palette_ref);

    // Indice de la celda con ese id, o -1 si la zona no lo tiene.
    int tile_index_of(const std::string& id) const;

    void set_tile(uint16_t x, uint16_t y, uint16_t tile_index);

    // Indice del tipo de celda de la zona.
    uint16_t tile_index_at(uint16_t x, uint16_t y) const;

    // Obtiene los datos de la celda en (x, y)
    const Tile& tile_at(uint16_t x, uint16_t y) const;

    std::size_t tile_count() const;

    // Determina si una celda es "solida" en el sentido de si el jugador puede pasar
    // por encima o no.
    bool is_solid_at(uint16_t x, uint16_t y) const;

    // Devuelve true si la posicion cae adentro de la zona
    bool contains(float x, float y) const;

    void add_entity(const EntitySpawn& entity);
    const std::vector<EntitySpawn>& entities() const;

    // Retorna la primera entidad del tipo solicitado, o nullptr si no se encuentra en la zona.
    const EntitySpawn* find_entity(EntityKind kind) const;

    bool in_bounds(uint16_t x, uint16_t y) const;

private:
    uint16_t zone_id;
    ZoneType zone_type;
    uint8_t level;
    uint16_t zone_width;
    uint16_t zone_height;
    std::shared_ptr<const std::vector<Tile>> tile_palette_ref;
    std::vector<Tile> tile_palette_fallback;
    std::vector<uint16_t> tiles;
    std::vector<EntitySpawn> entity_spawns;
    std::size_t index_at(uint16_t x, uint16_t y) const;
    const Tile& tile_def_at(uint16_t tile_index) const;
    const std::vector<Tile>& palette_storage() const;
};

#endif  // ZONE_H
