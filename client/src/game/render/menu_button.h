#ifndef MENU_BUTTON_H
#define MENU_BUTTON_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "nine_slice.h"
#include "style.h"
#include "text_renderer.h"

class MenuButton {
public:
    MenuButton(SDL2pp::Texture& texture, TextRenderer& text, const std::string& label,
               SDL_Color label_color = style::CREAM);

    // Dibuja en new_area y la recuerda para contains
    void draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& new_area);

    // true si el punto cae en el boton
    bool contains(int x, int y) const;
    // Cambia el texto del boton
    void set_label(const std::string& new_label);

    // Deja de responder a clicks hasta el proximo draw
    void hide();

private:
    NineSlice frame;
    TextRenderer& text;
    std::string label;
    SDL_Color label_color;
    SDL2pp::Rect area;
};

#endif  // MENU_BUTTON_H
