#ifndef VICTORY_SCREEN_H
#define VICTORY_SCREEN_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "dark_overlay.h"
#include "menu_button.h"
#include "nine_slice.h"
#include "text_renderer.h"

class VictoryScreen {
public:
    VictoryScreen(SDL2pp::Texture& logo, SDL2pp::Texture& button_texture, TextRenderer& text);

    // Muestra la pantalla de victoria
    void show();
    // Oculta la pantalla
    void hide();
    // true si la pantalla esta visible
    bool is_visible() const;
    // Dibuja la pantalla si esta visible
    void draw(SDL2pp::Renderer& renderer);

    // true si el click cae en Continuar
    bool hit_continue(int x, int y) const;
    // true si el click cae en Salir
    bool hit_exit(int x, int y) const;

private:
    SDL2pp::Texture& logo;
    bool visible = false;
    DarkOverlay overlay;
    MenuButton continue_button;
    MenuButton exit_button;
};

#endif  // VICTORY_SCREEN_H
