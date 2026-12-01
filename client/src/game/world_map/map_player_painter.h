#ifndef MAP_PLAYER_PAINTER_H
#define MAP_PLAYER_PAINTER_H

#include <cstdint>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../render/name_tag_painter.h"
#include "map/map.h"
#include "messages/world_snapshot.h"

#include "world_map_data.h"

class MapPlayerPainter {
public:
    MapPlayerPainter(const Map& game_map, const WorldMapData& data, const NameTagPainter& name_tags,
                     uint32_t local_player_id);

    // Dibuja un punto por jugador sobre la imagen del mapa
    void draw(SDL2pp::Renderer& renderer, const std::vector<PlayerSnapshot>& players,
              const SDL2pp::Rect& image_area, const SDL2pp::Point& image_size) const;

private:
    const Map& game_map;
    const WorldMapData& data;
    const NameTagPainter& name_tags;
    uint32_t local_player_id;

    void draw_dot(SDL2pp::Renderer& renderer, const SDL2pp::Point& center, bool is_local) const;
};

#endif  // MAP_PLAYER_PAINTER_H
