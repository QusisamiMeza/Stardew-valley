#ifndef WORLD_MAP_PANEL_H
#define WORLD_MAP_PANEL_H

#include <SDL2pp/SDL2pp.hh>

#include "../render/close_button.h"
#include "../render/text_renderer.h"

class WorldMapPanel {
public:
    WorldMapPanel(SDL2pp::Texture& sheet, SDL2pp::Texture& button_icon, SDL2pp::Texture& close_icon,
                  TextRenderer& text);

    void open();
    void close();
    bool is_open() const;
    void draw(SDL2pp::Renderer& renderer);
    bool hit_button(int x, int y) const;
    bool hit_close(int x, int y) const;

private:
    SDL2pp::Texture& sheet;
    SDL2pp::Texture& button_icon;
    CloseButton close_button;
    TextRenderer& text;
    SDL2pp::Rect button;
    bool opened = false;
};

#endif  // WORLD_MAP_PANEL_H
