#ifndef MAP_VALIDATOR_H
#define MAP_VALIDATOR_H

#include <string>
#include <vector>

#include "map.h"

// Verifica que un mapa tenga los componentes esenciales del juego, no puede faltar la granja, el
// pueblo ni la mazmorra con sus niveles. 
class MapValidator {
public:
    MapValidator();

    // Devuelve la lista de problemas del mapa: vacia si el mapa es valido.
    // Se devuelven todos los errores juntos (no solo el primero) para que el
    // editor pueda mostrarlos de una.
    std::vector<std::string> validate(const Map& map) const;

    MapValidator(const MapValidator&) = delete;
    MapValidator& operator=(const MapValidator&) = delete;

private:
    std::string zone_label(const Zone& zone) const;
    std::size_t count_entities(const Zone& zone, EntityKind kind) const;

    void check_zone_dimensions(const Zone& zone, std::vector<std::string>& errors) const;
    void check_unique_zone_ids(const Map& map, std::vector<std::string>& errors) const;
    void check_farm(const Map& map, std::vector<std::string>& errors) const;
    void check_town(const Map& map, std::vector<std::string>& errors) const;
    void check_dungeon(const Map& map, std::vector<std::string>& errors) const;
    void check_portals(const Map& map, std::vector<std::string>& errors) const;
    void check_npc_names(const Map& map, std::vector<std::string>& errors) const;
};

#endif  // MAP_VALIDATOR_H
