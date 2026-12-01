#ifndef SHEET_H
#define SHEET_H

#include <array>

#include <SDL2pp/SDL2pp.hh>

#include "../render/drawable.h"
#include "messages/player_snapshot.h"


class Sheet {
public:
    struct Layout {
        int frame_w;
        int frame_h;
        int step_x;
        int row_step_y;
        std::array<int, 3> view_rows;  //{down, left/right, up}
    };

    Sheet(SDL2pp::Texture& texture, const Layout& layout);

    // Capa con el frame frame_index de la hoja para esa direccion
    Layer layer(SDL2pp::Point origin, Direction dir, int frame_index,
                SDL2pp::Point offset = SDL2pp::Point(0, 0)) const;

private:
    SDL2pp::Texture& texture;
    Layout layout;

    SDL2pp::Rect frame(SDL2pp::Point origin, Direction dir, int frame_index) const;
};

#endif
