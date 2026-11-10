#ifndef CAMERA_H
#define CAMERA_H

#include <SDL2pp/SDL2pp.hh>

struct WorldPoint {
    float x;
    float y;
};

class Camera {
public:
    void center_on(float tile_x, float tile_y, int view_w, int view_h, int map_w_tiles,
                   int map_h_tiles);

    SDL2pp::Point world_to_screen(float tile_x, float tile_y) const;
    WorldPoint screen_to_world(int screen_x, int screen_y) const;

private:
    int offset_x = 0;
    int offset_y = 0;
};

#endif
