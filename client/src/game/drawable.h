#ifndef DRAWABLE_H
#define DRAWABLE_H

#include <vector>

#include <SDL2pp/SDL2pp.hh>

struct Layer {
    SDL2pp::Texture* texture;
    SDL2pp::Rect src;
};

struct Drawable {
    float sort_y = 0.0f;  // y de los pies/base en tiles
    SDL2pp::Rect dst;     // en coordenadas de pantalla
    SDL_RendererFlip flip = SDL_FLIP_NONE;
    std::vector<Layer> layers;  // de abajo hacia arriba
    bool on_ground = false;
};

#endif
