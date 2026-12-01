#ifndef CAMERA_H
#define CAMERA_H

#include <SDL2pp/SDL2pp.hh>

#include "world_point.h"

class Camera {
public:
    // Centra la camara en el punto sin mostrar fuera del mapa
    void center_on(float tile_x, float tile_y, int view_w, int view_h, int map_w_tiles,
                   int map_h_tiles);

    // Pasa de tiles del mundo a pixeles de pantalla
    SDL2pp::Point world_to_screen(float tile_x, float tile_y) const;
    // Pasa de pixeles de pantalla a tiles del mundo
    WorldPoint screen_to_world(int screen_x, int screen_y) const;

private:
    int offset_x = 0;
    int offset_y = 0;
};

#endif
