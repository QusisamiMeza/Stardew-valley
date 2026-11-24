#ifndef ZONE_H
#define ZONE_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "entity_spawn.h"
#include "tile.h"

// Zonas (escenas) de un mapa.
enum class ZoneType : uint8_t {
    FARM = 0,
    TOWN,
    DUNGEON,
    BARN,
    HOUSE,
    COMMUNITY_CENTER,
};

// Niveles de la mazmorra: 0 es la entrada (sin enemigos), del 1 al 10 son los niveles
const uint8_t DUNGEON_ENTRANCE_LEVEL = 0;
const uint8_t DUNGEON_LAST_LEVEL = 10;
// Cofres por nivel de la mazmorra (niveles 1 a 10)
const std::size_t MIN_CHESTS_PER_LEVEL = 1;
const std::size_t MAX_CHESTS_PER_LEVEL = 3;
const std::size_t MIN_ENEMY_SPAWNS_PER_LEVEL = 4;
const std::size_t MAX_ENEMY_SPAWNS_PER_LEVEL = 64;
// Trampas por nivel de la mazmorra (niveles 1 a 10), de cada tipo: pinches y lanzallamas
const std::size_t MIN_TRAPS_PER_TYPE_PER_LEVEL = 2;
const std::size_t MAX_TRAPS_PER_TYPE_PER_LEVEL = 16;
const std::size_t MAX_BEDS_PER_MAP = 8;

// Conversiones enum <-> string para el .toml.
const char* zone_type_name(ZoneType type);
bool zone_type_from_name(const std::string& name, ZoneType& type);

// Se intentó agregar una entidad por encima del máximo permitido.
class EntityLimitError: public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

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
    // (los tipos nuevos solo deben agregarse al final). La cobertura de los objetos
    // no se recalcula: la paleta se asigna antes de colocarlos, y la huella de un
    // tile ya colocado no debe cambiar.
    void set_palette(const std::vector<Tile>& palette);
    void set_palette_ref(std::shared_ptr<const std::vector<Tile>> palette_ref);

    // Indice de la celda con ese id, o -1 si la zona no lo tiene.
    int tile_index_of(const std::string& id) const;

    // Indice de la celda con ese asset_path, o -1 si la zona no lo tiene.
    int tile_index_of_asset_path(const std::string& asset_path) const;

    // En BACKGROUND y WALL escribe la celda. En DECORATION y FOREGROUND coloca el objeto con
    // ancla en (x, y): marca su huella y borra los objetos de esa capa que pise. Lanza
    // std::invalid_argument si la huella sale de la zona.
    void set_tile(uint16_t x, uint16_t y, TileLayer layer, uint16_t tile_index);

    // En BACKGROUND y WALL deja la celda en NO_TILE. En DECORATION y FOREGROUND borra el objeto
    // que cubre la celda, desde cualquier celda de su huella.
    void clear_tile(uint16_t x, uint16_t y, TileLayer layer);

    // Indice del tipo de celda de la zona. En DECORATION y FOREGROUND, una celda cubierta
    // por la huella de un objeto devuelve NO_TILE.
    uint16_t tile_index_at(uint16_t x, uint16_t y, TileLayer layer) const;

    // Determina si la celda tiene un tile en esa capa (no es NO_TILE).
    bool has_tile_at(uint16_t x, uint16_t y, TileLayer layer) const;

    // Obtiene los datos de la celda en (x, y). Precondicion: has_tile_at.
    const Tile& tile_at(uint16_t x, uint16_t y, TileLayer layer) const;

    // Cantidad de celdas por capa.
    std::size_t tile_count() const;

    // Determina si la huella de algun objeto de la capa (DECORATION o FOREGROUND) cubre (x, y).
    // Si es asi, devuelve true y las coordenadas de su ancla.
    bool object_covers(uint16_t x, uint16_t y, uint16_t& anchor_x, uint16_t& anchor_y,
                       TileLayer layer = TileLayer::FOREGROUND) const;

    // Determina si una celda es "solida" en el sentido de si el jugador puede pasar
    // por encima o no.
    bool is_solid_at(uint16_t x, uint16_t y) const;

    // Determina si la celda la ocupa una entidad que no se puede atravesar
    bool is_occupied_at(uint16_t x, uint16_t y) const;

    // Devuelve true si la posicion cae adentro de la zona
    bool contains(float x, float y) const;

    // Determina si la zona puede tener un portal hacia la zona objetivo.
    bool can_connect_to(const Zone& target) const;

    void add_entity(const EntitySpawn& entity);
    const std::vector<EntitySpawn>& entities() const;

    // Retorna la primera entidad del tipo solicitado, o nullptr si no se encuentra en la zona.
    const EntitySpawn* find_entity(EntityKind kind) const;

    // Retorna la entidad del tipo solicitado cuya posicion cae en la celda (x, y), o nullptr.
    const EntitySpawn* find_entity_at(EntityKind kind, uint16_t x, uint16_t y) const;

    const EntitySpawn* find_entity_by_label(EntityKind kind, const std::string& label) const;

    // Quita la entidad del tipo solicitado cuya posicion cae en la celda (x, y).
    // Retorna false si no habia ninguna.
    bool remove_entity_at(EntityKind kind, uint16_t x, uint16_t y);

    bool in_bounds(uint16_t x, uint16_t y) const;

private:
    struct AnchorOffset {
        uint8_t dx;
        uint8_t dy;
    };

    uint16_t zone_id;
    ZoneType zone_type;
    uint8_t level;
    uint16_t zone_width;
    uint16_t zone_height;
    std::shared_ptr<const std::vector<Tile>> tile_palette_ref;
    std::vector<Tile> tile_palette_fallback;
    std::array<std::vector<uint16_t>, static_cast<std::size_t>(TileLayer::LAYER_COUNT)>
            layers_tiles;
    // Desplazamiento hasta el ancla en cada celda cubierta, por capa con huella
    std::map<TileLayer, std::vector<AnchorOffset>> layers_anchors;
    std::vector<EntitySpawn> entity_spawns;
    std::size_t index_at(uint16_t x, uint16_t y) const;
    std::size_t count_beds() const;
    // Una entidad esta en la celda (x, y) si su posicion, truncada con floor, coincide.
    bool is_entity_in_cell(const EntitySpawn& entity, uint16_t x, uint16_t y) const;

    // Determina si la huella del objeto con ancla en (x, y) cabe en la zona.
    bool footprint_in_bounds(uint16_t x, uint16_t y, const Tile& object) const;

    // Desde una zona dungeon: la entrada lleva al pueblo o al nivel 1, y el nivel n lleva al
    // n + 1 o a la entrada.
    bool can_connect_inside_dungeon(const Zone& target) const;

    // Coloca el objeto con ancla en (x, y) y marca su huella, borrando los que pise.
    // Precondicion: footprint_in_bounds.
    void put_object(TileLayer layer, uint16_t x, uint16_t y, uint16_t tile_index);

    // Borra el objeto con ancla en (x, y) y desmarca su huella.
    void remove_object(TileLayer layer, uint16_t x, uint16_t y);

    // Las capas de decoraciones y objetos guardan anclas y pueden tener huella mayor a 1x1
    static bool has_footprint(TileLayer layer);

    const Tile& tile_def_at(uint16_t tile_index) const;
    const std::vector<Tile>& palette_storage() const;
};

#endif  // ZONE_H
