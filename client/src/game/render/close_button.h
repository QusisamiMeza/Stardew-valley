#ifndef CLOSE_BUTTON_H
#define CLOSE_BUTTON_H

#include <SDL2pp/SDL2pp.hh>

class CloseButton {
public:
    explicit CloseButton(SDL2pp::Texture& icon);

    void draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& panel);
    void hide();
    bool hit(int x, int y) const;

private:
    SDL2pp::Texture& icon;
    SDL2pp::Rect area;
};

#endif  // CLOSE_BUTTON_H
