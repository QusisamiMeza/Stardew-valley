#ifndef PLAYER_SPRITE_H
#define PLAYER_SPRITE_H

#include <SDL2pp/SDL2pp.hh>

#include "messages/player_snapshot.h"

class PlayerSprite {
public:
    void draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player) const;

};

#endif