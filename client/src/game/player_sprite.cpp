#include "player_sprite.h"

#include "../constants.h"

void PlayerSprite::draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player) const {
    int x = static_cast<int>(player.pos_x * TILE_SIZE) - SIZE_PLAYER / 2;
    int y = static_cast<int>(player.pos_y * TILE_SIZE) - SIZE_PLAYER / 2;

    renderer.SetDrawColor(255, 0, 0, 255);
    renderer.FillRect(SDL2pp::Rect(x, y, SIZE_PLAYER, SIZE_PLAYER));
}