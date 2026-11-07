#include "sheet.h"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>

namespace {
const std::unordered_map<Direction, int> VIEW_OF{
        {Direction::DOWN, 0},
        {Direction::LEFT, 1},
        {Direction::RIGHT, 1},
        {Direction::UP, 2},
};

int view_of(Direction d) {
    const auto it = VIEW_OF.find(d);
    return it != VIEW_OF.end() ? it->second : 0;
}
}  // namespace

Sheet::Sheet(SDL2pp::Texture& texture, const Layout& layout): texture(texture), layout(layout) {
    if (layout.frame_w <= 0 || layout.frame_h <= 0) {
        throw std::invalid_argument("Sheet: el tamanio del frame debe ser mayor a cero");
    }
    if (layout.step_x <= 0 || layout.row_step_y <= 0) {
        throw std::invalid_argument("Sheet: los pasos deben ser mayores a cero");
    }
    const auto is_negative = [](int row) { return row < 0; };
    if (std::any_of(layout.view_rows.begin(), layout.view_rows.end(), is_negative)) {
        throw std::invalid_argument("Sheet: las filas no pueden ser negativas");
    }
}

SDL2pp::Rect Sheet::frame(SDL2pp::Point origin, Direction dir, int frame_index) const {
    return SDL2pp::Rect(origin.x + frame_index * layout.step_x,
                        origin.y + layout.view_rows[view_of(dir)] * layout.row_step_y,
                        layout.frame_w, layout.frame_h);
}

Layer Sheet::layer(SDL2pp::Point origin, Direction dir, int frame_index,
                   SDL2pp::Point offset) const {
    return {&texture, frame(origin, dir, frame_index), offset};
}
