#ifndef HUD_H
#define HUD_H

#include <SDL2pp/SDL2pp.hh>

#include "../sprites/sprite_catalog.h"

#include "clock_hud.h"
#include "game_types.h"
#include "money_hud.h"
#include "stat_bar.h"

class Hud {
public:
    explicit Hud(const SpriteCatalog& sprites, TextRenderer& text);

    // Dibuja vida, energia, reloj y dinero del jugador
    void draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player, uint16_t minute_of_day,
              uint8_t day) const;

private:
    StatBar health;
    StatBar energy;
    ClockHud clock;
    MoneyHud money;
};

#endif  // HUD_H
