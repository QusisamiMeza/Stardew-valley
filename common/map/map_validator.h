#ifndef MAP_VALIDATOR_H
#define MAP_VALIDATOR_H

#include <string>
#include <vector>

#include "map.h"

class TrapRules;

class MapValidator {
public:
    MapValidator();

    // Valida la estructura del mapa y retorna la lista de errores (vacía si es válido).
    std::vector<std::string> validate(const Map& map) const;

    MapValidator(const MapValidator&) = delete;
    MapValidator& operator=(const MapValidator&) = delete;

private:
    // Retorna una etiqueta descriptiva de la zona para mensajes de error.
    std::string zone_label(const Zone& zone) const;

    // Retorna el nombre descriptivo de un tipo de entidad para mensajes de error.
    std::string entity_label(EntityKind kind) const;

    // Cuenta las entidades de un tipo específico presentes en una zona.
    std::size_t count_entities(const Zone& zone, EntityKind kind) const;

    // Cuenta las entidades de un tipo y con un label específicos presentes en una zona.
    std::size_t count_entities(const Zone& zone, EntityKind kind, const std::string& label) const;

    // Verifica que las dimensiones de las zonas sean válidas.
    void check_zone_dimensions(const Zone& zone, std::vector<std::string>& errors) const;

    // Verifica que cada celda tenga un tile válido para su capa. Cubre los mapas
    // armados por código, que no pasan por el parser. Las huellas no se revisan:
    // Zone no permite que se pisen ni que salgan de la zona.
    void check_layers(const Zone& zone, std::vector<std::string>& errors) const;

    // Verifica que los identificadores de las zonas sean únicos.
    void check_unique_zone_ids(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que el mapa tenga la granja.
    void check_farm(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que el mapa tenga el pueblo, con sus comerciantes.
    void check_town(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que en el pueblo esté cada comerciante una sola vez.
    void check_merchants(const Zone& town, std::vector<std::string>& errors) const;

    // Verifica la estructura y los niveles requeridos de la mazmorra.
    void check_dungeon(const Map& map, std::vector<std::string>& errors) const;

    // Etiqueta de una zona de la mazmorra con su nivel, para mensajes de error.
    std::string dungeon_label(const Zone& zone) const;

    // Verifica que haya una zona por nivel: la entrada (0) y los niveles 1 a 10.
    void check_dungeon_levels(const Map& map, std::vector<std::string>& errors) const;

    // Verifica los portales de la mazmorra: la entrada tiene un next y la salida al pueblo, cada
    // nivel tiene un next y un exit, y el pueblo lleva a la entrada.
    void check_dungeon_portals(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que cada nivel (1 a 10) tenga entre MIN_CHESTS_PER_LEVEL y MAX_CHESTS_PER_LEVEL
    // cofres, y que no haya cofres en otras zonas (incluida la entrada).
    // TODO: Ver de agregar más reglas
    void check_dungeon_chests(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que cada nivel (1 a 10) tenga entre MIN_ENEMY_SPAWNS_PER_LEVEL y
    // MAX_ENEMY_SPAWNS_PER_LEVEL spawns de enemigos, que no haya en otras zonas (incluida la
    // entrada) y que ninguno esté sobre una celda sólida.
    void check_dungeon_enemy_spawns(const Map& map, std::vector<std::string>& errors) const;

    // Verifica las trampas: solo en los niveles 1 a 10, con un label conocido, los pinches sobre
    // una celda no sólida, los lanzallamas sobre una pared, y entre MIN_TRAPS_PER_TYPE_PER_LEVEL y
    // MAX_TRAPS_PER_TYPE_PER_LEVEL de cada tipo por nivel.
    void check_dungeon_traps(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que el lanzallamas esté sobre una pared y dispare hacia una celda transitable, libre
    // y no reservada
    void check_flamethrower(const Zone& zone, const TrapRules& rules,
                            const EntitySpawn& flamethrower,
                            std::vector<std::string>& errors) const;

    // Verifica la cantidad de trampas de un tipo en un nivel
    void check_trap_count(const Zone& zone, const std::string& label, std::size_t count,
                          std::vector<std::string>& errors) const;

    // Verifica que el portal next lleve al nivel siguiente (o a la entrada desde el último).
    void check_next_portal_target(const Zone& zone, const Zone& target,
                                  std::vector<std::string>& errors) const;

    // Verifica que la zona tenga exactamente un portal con ese label.
    void check_portal_count(const Zone& zone, const std::string& label, std::size_t count,
                            std::vector<std::string>& errors) const;

    // Por cada zona de REQUIRED_INTERIORS, sus zonas interiores existen, son únicas y tienen un
    // portal a cada uno.
    void check_interiors(const Map& map, std::vector<std::string>& errors) const;

    // La zona tiene exactamente un zona interior de ese tipo en el mapa y un portal que lleva a él.
    void check_interior(const Map& map, const Zone& zone, ZoneType interior_zone,
                        std::vector<std::string>& errors) const;

    // Por cada zona de REQUIRED_PORTALS, algún portal lleva a la zona indicada: la salida de la
    // casa, el granero y el centro comunitario, y la ida y vuelta entre la granja y el pueblo.
    void check_required_portals(const Map& map, std::vector<std::string>& errors) const;

    // Cantidad de zonas de type en el mapa.
    std::size_t count_zones(const Map& map, ZoneType type) const;

    // La zona tiene al menos un portal que lleva a una zona target_type.
    bool has_portal_to(const Map& map, const Zone& zone, ZoneType target_type) const;

    // Verifica que el centro comunitario tenga exactamente un set de cada tipo (BUNDLE_LABELS),
    // sin sets desconocidos, y que no haya sets fuera de él.
    void check_community_center_bundles(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que los portales apunten a zonas existentes y celdas transitables, y que se
    // puedan conectar las zonas que unen (Zone::can_connect_to).
    void check_portals(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que todos los NPCs tengan un nombre asignado.
    void check_npc_names(const Map& map, std::vector<std::string>& errors) const;

    // Verifica que las entidades no estén posicionadas sobre celdas sólidas.
    void check_walkable_entities(const Map& map, std::vector<std::string>& errors) const;
};

#endif  // MAP_VALIDATOR_H
