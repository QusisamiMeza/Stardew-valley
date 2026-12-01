#ifndef NINE_SLICE_H
#define NINE_SLICE_H

#include <SDL2pp/SDL2pp.hh>


class NineSlice {
public:
    NineSlice(SDL2pp::Texture& texture, int corner, int stretch, int scale);

    // Dibuja la textura estirada a area sin deformar las esquinas
    void draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area) const;

private:
    SDL2pp::Texture& texture;
    int corner;
    int stretch;
    int scale;
};

#endif  // NINE_SLICE_H
