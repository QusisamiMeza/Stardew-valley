#ifndef HUD_H
#define HUD_H

#include <SDL2pp/SDL2pp.hh>

#include "../sprites/sprite_catalog.h"

#include "game_types.h"
#include "stat_bar.h"

class Hud {
public:
    explicit Hud(const SpriteCatalog& sprites);

    void draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player) const;

private:
    StatBar health;
    StatBar energy;
};

#endif  // HUD_H
