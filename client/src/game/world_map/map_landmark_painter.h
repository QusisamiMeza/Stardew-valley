#ifndef MAP_LANDMARK_PAINTER_H
#define MAP_LANDMARK_PAINTER_H

#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../render/text_renderer.h"
#include "map/map.h"

#include "world_map_data.h"

class MapLandmarkPainter {
public:
    MapLandmarkPainter(const Map& game_map, const WorldMapData& data, TextRenderer& text);

    // Dibuja los nombres de los lugares sobre la imagen del mapa
    void draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& image_area,
              const SDL2pp::Point& image_size) const;

private:
    struct Landmark {
        std::string name;
        SDL2pp::Point pixel;  // en la imagen
    };

    TextRenderer& text;
    std::vector<Landmark> landmarks;

    void add(const std::string& name, const std::optional<SDL2pp::Point>& pixel);

    SDL2pp::Rect label_box(const std::string& name, const SDL2pp::Point& anchor,
                           const SDL2pp::Rect& image_area) const;
    void draw_label(SDL2pp::Renderer& renderer, const std::string& name,
                    const SDL2pp::Rect& box) const;
};

#endif  // MAP_LANDMARK_PAINTER_H
