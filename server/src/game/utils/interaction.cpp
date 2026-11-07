#include "interaction.h"

namespace interaction {

bool target_tile(const Zone& zone, const Player& player_ref, TilePos& tile) {
    const Position player_pos = player_ref.position();
    const Direction player_facing = player_ref.get_body().facing;

    tile.x = tile_coord(player_pos.x);
    tile.y = tile_coord(player_pos.y);

    if (tile.x == UINT16_MAX || tile.y == UINT16_MAX) {
        return false;
    }

    switch (player_facing) {
        case Direction::UP:
            tile.y -= 1;
            break;
        case Direction::DOWN:
            tile.y += 1;
            break;
        case Direction::LEFT:
            tile.x -= 1;
            break;
        case Direction::RIGHT:
            tile.x += 1;
            break;
        case Direction::NONE:
            return false;
    }

    if (!zone.in_bounds(tile.x, tile.y)) {
        return false;
    }

    return true;
}

}  // namespace interaction
