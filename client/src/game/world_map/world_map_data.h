#ifndef WORLD_MAP_DATA_H
#define WORLD_MAP_DATA_H

#include <map>
#include <optional>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "map/zone.h"

class WorldMapData {
public:
    explicit WorldMapData(const std::string& map_name);

    // Ruta de la imagen del mapa del mundo
    const std::string& image_path() const;
    // Punto de la imagen que corresponde a (x, y) en la zona, nullopt si no aparece
    std::optional<SDL2pp::Point> locate(ZoneType zone, float x, float y) const;

private:
    std::string image;
    int tile_size = 0;
    std::map<ZoneType, SDL2pp::Point> zone_origins;
    std::map<ZoneType, SDL2pp::Point> interior_doors;
};

#endif  // WORLD_MAP_DATA_H
