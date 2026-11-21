#ifndef DRAWABLE_H
#define DRAWABLE_H

#include <vector>

#include <SDL2pp/SDL2pp.hh>

struct Layer {
    SDL2pp::Texture* texture;
    SDL2pp::Rect src;
    SDL2pp::Point offset = SDL2pp::Point(
            0, 0);  // desplazamiento respecto a Drawable::dst, en pixeles del sprite (sin escalar
    float scale = 1.0f;  // 1 = tamaño normal; solo lo usan capas que no van a escala del cuerpo
    double angle = 0.0;
    SDL_Color tint = {255, 255, 255, 255};  // blanco = sin tinte
};

struct Drawable {
    float sort_y = 0.0f;  // y de los pies/base en tiles
    SDL2pp::Rect dst;     // caja ancla en pantalla; las capas se ubican respecto a ella
    SDL_RendererFlip flip = SDL_FLIP_NONE;
    std::vector<Layer> layers;  // de abajo hacia arriba
    bool on_ground = false;
};

#endif
