#ifndef GAME_RENDERER_H
#define GAME_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "messages/world_snapshot.h"

#include "player_sprite.h"

class GameRenderer {
public:
    explicit GameRenderer(SDL2pp::Renderer& renderer);

    void render(const WorldSnapshot& snapshot);

private:
    SDL2pp::Renderer& renderer;
    PlayerSprite player_sprite;
};

#endif
