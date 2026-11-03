#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include <cstdint>
#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "map/map.h"
#include "map/tile.h"
#include "map/zone.h"

#include "camera.h"

class MapRenderer {
public:
    MapRenderer(SDL2pp::Renderer& renderer, const Map& map);

    void draw_background(uint16_t zone_id, const Camera& camera);

    MapRenderer(const MapRenderer&) = delete;
    MapRenderer& operator=(const MapRenderer&) = delete;

private:
    SDL2pp::Renderer& renderer;
    const Map& map;

    std::unordered_map<std::string, SDL2pp::Texture> tile_textures;

    std::unordered_map<uint16_t, SDL2pp::Texture> baked_zones;

    void load_tile_textures();

    SDL2pp::Texture& bake_zone(const Zone& zone);

    SDL2pp::Rect source_rect_for(const Tile& tile) const;
};

#endif  // MAP_RENDERER_H
