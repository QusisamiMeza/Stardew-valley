#include "player_sprite.h"

#include "../constants.h"

PlayerSprite::PlayerSprite(SDL2pp::Renderer& renderer):
        body(renderer, ASSETS_PATH PATH_PLAYER_BASE) {}

void PlayerSprite::draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player) {
    SDL2pp::Rect source(0, 0, FRAME_WIDTH, FRAME_HEIGHT);

    int width = FRAME_WIDTH * SPRITE_SCALE;
    int height = FRAME_HEIGHT * SPRITE_SCALE;
    int x = static_cast<int>(player.pos_x * TILE_SIZE) - width / 2;
    int y = static_cast<int>(player.pos_y * TILE_SIZE) - height / 2;
    SDL2pp::Rect destination(x, y, width, height);

    renderer.Copy(body, source, destination);
}
