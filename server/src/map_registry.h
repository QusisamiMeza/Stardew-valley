#ifndef MAP_REGISTRY_H
#define MAP_REGISTRY_H

#include <map>
#include <string>
#include <vector>

#include "../../common/map/map.h"

// Registro de mapas cargados desde un directorio de archivos .toml. El server
// lo arma una sola vez al arrancar y despues es solo lectura: CREATE_GAME
// valida el mapa pedido contra aca. Por eso no lleva mutex.
class MapRegistry {
public:
    // Carga todos los .toml del directorio.
    explicit MapRegistry(const std::string& dir_path);
    const Map* find(const std::string& name) const;

    MapRegistry(const MapRegistry&) = delete;
    MapRegistry& operator=(const MapRegistry&) = delete;

private:
    std::map<std::string, Map> maps_by_name;
    std::string describe_invalid(const std::string& path, const std::vector<std::string>& errors) const;
};

#endif  // MAP_REGISTRY_H
