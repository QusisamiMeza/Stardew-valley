#ifndef MAP_H
#define MAP_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Tipos de tile disponibles. Aca solo importa la geometria (y si el tile
// bloquea o no el paso); el sprite que le corresponde lo decide el cliente.
enum class TileType : uint16_t {
    GRASS = 0,
    DIRT,
    PATH,
    SAND,
    WATER,
    FLOOR,
    WALL,
    ROCK,
    TREE,
    FENCE,
};

// Zonas (escenas) de un mapa. La mazmorra se compone de varias zonas
// DUNGEON, una por nivel.
enum class ZoneType : uint8_t {
    FARM = 0,
    TOWN,
    DUNGEON,
};

// Entidades fijas que el mapa declara. El server las materializa al cargar
// el mapa (cama, spawn) o las evalua en cada movimiento (portales).
enum class EntityKind : uint8_t {
    BED = 0,
    SPAWN_POINT,
    PORTAL,
    NPC,
};

// Ubicacion de una entidad fija, en tiles (el centro (x, y) cae dentro del
// tile (floor(x), floor(y))). Los campos target_* solo tienen sentido para
// PORTAL: zona y posicion de llegada.
struct EntitySpawn {
    EntityKind kind;
    float x;
    float y;
    uint16_t target_zone;
    float target_x;
    float target_y;
    std::string label;  // nombre del NPC; vacio para el resto
};

// true si el tile bloquea el paso. Agregar un tile nuevo es agregar el enum
// y su entrada en el mapa de equivalencias del .cpp (OCP).
bool tile_is_solid(TileType tile);

// Zona = escena independiente con su propia grilla de tiles.
class Zone {
public:
    Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height);

    uint16_t id() const;
    ZoneType type() const;
    uint8_t dungeon_level() const;
    uint16_t width() const;
    uint16_t height() const;

    // Precondicion: (x, y) dentro de la grilla.
    void set_tile(uint16_t x, uint16_t y, TileType tile);
    TileType tile_at(uint16_t x, uint16_t y) const;

    std::size_t tile_count() const;

    // Para colisiones: fuera de la grilla cuenta como solido, asi el jugador
    // no puede salirse del borde de la zona.
    bool is_solid_at(uint16_t x, uint16_t y) const;

    // true si la posicion (en tiles) cae dentro de la grilla.
    bool contains(float x, float y) const;

    void add_entity(const EntitySpawn& entity);
    const std::vector<EntitySpawn>& entities() const;

    // Primera entidad de ese tipo, o nullptr si la zona no la tiene.
    // Referencia prestada (no ownership): la memoria la posee la Zone.
    const EntitySpawn* find_entity(EntityKind kind) const;

private:
    uint16_t zone_id;
    ZoneType zone_type;
    uint8_t level;
    uint16_t zone_width;
    uint16_t zone_height;
    std::vector<TileType> tiles;
    std::vector<EntitySpawn> entity_spawns;

    bool in_bounds(uint16_t x, uint16_t y) const;
    std::size_t index_at(uint16_t x, uint16_t y) const;
};

// Mapa completo de una partida: un conjunto de zonas con ids unicos.
// La granja es la zona donde los jugadores spawnean.
class Map {
public:
    explicit Map(std::string name);

    const std::string& name() const;

    void add_zone(const Zone& zone);
    std::vector<Zone>& zones();
    const std::vector<Zone>& zones() const;

    Zone* find_zone(uint16_t zone_id);

    const Zone* find_zone(uint16_t zone_id) const;

    const Zone* farm_zone() const;

private:
    std::string map_name;
    std::vector<Zone> zone_list;
};

#endif  // MAP_H
