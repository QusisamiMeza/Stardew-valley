#ifndef PLAYER_SPRITE_H
#define PLAYER_SPRITE_H

#include <SDL2pp/SDL2pp.hh>

#include "messages/player_snapshot.h"

class PlayerSprite {
private:
    SDL2pp::Texture body;

public:
    explicit PlayerSprite(SDL2pp::Renderer& renderer);
    void draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player);

};

#endif