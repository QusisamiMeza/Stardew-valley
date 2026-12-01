#ifndef CLOSE_BUTTON_H
#define CLOSE_BUTTON_H

#include <SDL2pp/SDL2pp.hh>

class CloseButton {
public:
    explicit CloseButton(SDL2pp::Texture& icon);

    // Dibuja la X en la esquina superior derecha de panel
    void draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& panel);
    // Deja de responder a clicks hasta el proximo draw
    void hide();
    // true si el click cae en la X
    bool hit(int x, int y) const;

private:
    SDL2pp::Texture& icon;
    SDL2pp::Rect area;
};

#endif  // CLOSE_BUTTON_H
