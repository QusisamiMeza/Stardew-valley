#ifndef VICTORY_SCREEN_H
#define VICTORY_SCREEN_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "nine_slice.h"
#include "text_renderer.h"

class VictoryScreen {
public:
    VictoryScreen(SDL2pp::Texture& logo, SDL2pp::Texture& button_texture, TextRenderer& text);

    void show();
    void hide();
    bool is_visible() const;
    void draw(SDL2pp::Renderer& renderer);

    bool hit_continue(int x, int y) const;
    bool hit_exit(int x, int y) const;

private:
    SDL2pp::Texture& logo;
    NineSlice button_frame;
    TextRenderer& text;
    bool visible = false;
    SDL2pp::Rect continue_button;
    SDL2pp::Rect exit_button;

    void draw_button(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area,
                     const std::string& label);
};

#endif  // VICTORY_SCREEN_H
