#ifndef MAP_REGISTRY_H
#define MAP_REGISTRY_H

#include <map>
#include <string>
#include <vector>

#include "../../common/map/map.h"
#include "../../common/protocol/messages.h"

// Nombre del mapa por defecto del servidor.
constexpr const char* DEFAULT_MAP_NAME = "default";

// Registro de solo lectura con los mapas cargados al iniciar el servidor.
class MapRegistry {
public:
    // Carga todos los .toml del directorio.
    explicit MapRegistry(const std::string& dir_path);
    const Map* find(const std::string& name) const;
    std::vector<WorldInfo> list() const;

    MapRegistry(const MapRegistry&) = delete;
    MapRegistry& operator=(const MapRegistry&) = delete;

private:
    std::map<std::string, Map> maps_by_name;
    std::string describe_invalid(const std::string& path,
                                 const std::vector<std::string>& errors) const;
};

#endif  // MAP_REGISTRY_H
