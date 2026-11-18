#include "interaction.h"

#include <cmath>

namespace interaction {

std::optional<Direction> facing_towards(Position from, TilePos tile) {
    // La celda en la que esta parado: no hay direccion que mirar.
    if (tile_coord(from.x) == tile.x && tile_coord(from.y) == tile.y) {
        return std::nullopt;
    }

    const float dx = (static_cast<float>(tile.x) + 0.5f) - from.x;
    const float dy = (static_cast<float>(tile.y) + 0.5f) - from.y;

    // Eje dominante. El empate exacto va al vertical, que es el default del
    // facing, asi una diagonal perfecta no depende del orden de los if.
    if (std::fabs(dx) > std::fabs(dy)) {
        return dx > 0.0f ? Direction::RIGHT : Direction::LEFT;
    }
    return dy > 0.0f ? Direction::DOWN : Direction::UP;
}

bool is_in_reach(const Player& player_ref, TilePos tile, float reach) {
    const Position player_pos = player_ref.position();
    const float center_x = static_cast<float>(tile.x) + 0.5f;
    const float center_y = static_cast<float>(tile.y) + 0.5f;

    const float dx = center_x - player_pos.x;
    const float dy = center_y - player_pos.y;
    return dx * dx + dy * dy <= reach * reach;
}

std::optional<TilePos> requested_tile(const Zone& zone, const Player& player_ref, float x, float y,
                                      float reach) {
    const uint16_t tile_x = tile_coord(x);
    const uint16_t tile_y = tile_coord(y);
    if (tile_x == UINT16_MAX || tile_y == UINT16_MAX) {
        return std::nullopt;
    }

    const TilePos tile{tile_x, tile_y};
    if (!zone.in_bounds(tile.x, tile.y)) {
        return std::nullopt;
    }

    if (!is_in_reach(player_ref, tile, reach)) {
        return std::nullopt;
    }

    return tile;
}

bool touches_tile(const Body& body, TilePos tile) {
    // Caja de la celda con el ancla en los pies (borde inferior), como cualquier Body.
    const Body tile_box(
            Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 1.0f),
            Hitbox(0.5f, 1.0f), body.player_zone_id);
    return body.collides_with(tile_box);
}

}  // namespace interaction
