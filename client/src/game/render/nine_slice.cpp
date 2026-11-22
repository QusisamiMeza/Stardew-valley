#include "nine_slice.h"

NineSlice::NineSlice(SDL2pp::Texture& texture, int corner, int stretch, int scale):
        texture(texture), corner(corner), stretch(stretch), scale(scale) {}

void NineSlice::draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area) const {
    const int c = corner * scale;
    const int src_x[3] = {0, corner, corner + stretch};
    const int src_w[3] = {corner, stretch, corner};
    const int dst_x[3] = {area.x, area.x + c, area.x + area.w - c};
    const int dst_w[3] = {c, area.w - 2 * c, c};

    const int src_y[3] = {0, corner, corner + stretch};
    const int src_h[3] = {corner, stretch, corner};
    const int dst_y[3] = {area.y, area.y + c, area.y + area.h - c};
    const int dst_h[3] = {c, area.h - 2 * c, c};

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            renderer.Copy(texture, SDL2pp::Rect(src_x[col], src_y[row], src_w[col], src_h[row]),
                          SDL2pp::Rect(dst_x[col], dst_y[row], dst_w[col], dst_h[row]));
        }
    }
}
