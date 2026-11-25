#ifndef MENU_BUTTON_H
#define MENU_BUTTON_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "nine_slice.h"
#include "text_renderer.h"

class MenuButton {
public:
    MenuButton(SDL2pp::Texture& texture, TextRenderer& text, const std::string& label);

    void draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& new_area);
    bool contains(int x, int y) const;

private:
    NineSlice frame;
    TextRenderer& text;
    std::string label;
    SDL2pp::Rect area;
};

#endif  // MENU_BUTTON_H
