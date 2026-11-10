#include "camera.h"

#include <algorithm>
#include <cmath>

#include "../../constants.h"

namespace {
int to_world_px(float tiles) { return static_cast<int>(std::lround(tiles * TILE_SCREEN_PX)); }

int clamp_axis(int desired, int view, int map_px) {
    if (map_px <= view) {
        return (map_px - view) / 2;
    }
    return std::clamp(desired, 0, map_px - view);
}
}  // namespace

void Camera::center_on(float tile_x, float tile_y, int view_w, int view_h, int map_w_tiles,
                       int map_h_tiles) {
    offset_x = clamp_axis(to_world_px(tile_x) - view_w / 2, view_w, map_w_tiles * TILE_SCREEN_PX);
    offset_y = clamp_axis(to_world_px(tile_y) - view_h / 2, view_h, map_h_tiles * TILE_SCREEN_PX);
}

SDL2pp::Point Camera::world_to_screen(float tile_x, float tile_y) const {
    return SDL2pp::Point(to_world_px(tile_x) - offset_x, to_world_px(tile_y) - offset_y);
}

WorldPoint Camera::screen_to_world(int screen_x, int screen_y) const {
    return WorldPoint{static_cast<float>(screen_x + offset_x) / TILE_SCREEN_PX,
                      static_cast<float>(screen_y + offset_y) / TILE_SCREEN_PX};
}
