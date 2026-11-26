#ifndef WORLD_MAP_PANEL_H
#define WORLD_MAP_PANEL_H

#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../render/close_button.h"
#include "../render/text_renderer.h"
#include "../sprites/texture_manager.h"

#include "map_landmark_painter.h"
#include "map_player_painter.h"
#include "world_map_data.h"

class WorldMapPanel {
public:
    WorldMapPanel(SDL2pp::Texture& sheet, SDL2pp::Texture& button_icon, SDL2pp::Texture& close_icon,
                  TextRenderer& text, TextureManager& textures, const WorldMapData& data,
                  const MapPlayerPainter& player_painter,
                  const MapLandmarkPainter& landmark_painters);
    void open();
    void close();
    bool is_open() const;
    void draw(SDL2pp::Renderer& renderer, const std::vector<PlayerSnapshot>& players);
    bool hit_button(int x, int y) const;
    bool hit_close(int x, int y) const;

private:
    SDL2pp::Texture& sheet;
    SDL2pp::Texture& button_icon;
    CloseButton close_button;
    TextRenderer& text;
    SDL2pp::Rect button;
    bool opened = false;
    TextureManager& textures;
    const WorldMapData& data;
    const MapPlayerPainter& player_painter;
    const MapLandmarkPainter& landmark_painter;

    SDL2pp::Point fitted_map_size(const SDL2pp::Point& view);
    void draw_sheet(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area);
    void draw_image(SDL2pp::Renderer& renderer, const std::vector<PlayerSnapshot>& players,
                    const SDL2pp::Rect& dst);
};

#endif  // WORLD_MAP_PANEL_H
