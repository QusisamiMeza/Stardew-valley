#ifndef DEATH_SCREEN_H
#define DEATH_SCREEN_H

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "dark_overlay.h"
#include "text_renderer.h"

class DeathScreen {
public:
    explicit DeathScreen(TextRenderer& text);

    // Muestra la pantalla un rato despues de desmayarse, salvo si termina el dia
    void update(bool is_fainted, bool is_day_ending, uint32_t now);
    // Dibuja la pantalla si esta visible
    void draw(SDL2pp::Renderer& renderer);

private:
    DarkOverlay overlay;
    TextRenderer& text;
    std::optional<uint32_t> died_at;
    bool visible = false;
};

#endif  // DEATH_SCREEN_H
