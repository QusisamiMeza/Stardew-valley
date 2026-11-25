#ifndef DAY_END_SCREEN_H
#define DAY_END_SCREEN_H

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "dark_overlay.h"
#include "menu_button.h"
#include "text_renderer.h"

class DayEndScreen {
public:
    DayEndScreen(SDL2pp::Texture& button_texture, TextRenderer& text);

    void update(bool is_day_ending, uint8_t current_day);
    void confirm();
    bool is_visible() const;
    bool hit_ok(int x, int y) const;
    void draw(SDL2pp::Renderer& renderer);

private:
    DarkOverlay overlay;
    MenuButton ok_button;
    TextRenderer& text;
    bool visible = false;
    bool confirmed = false;
    uint8_t day = 0;
};

#endif  // DAY_END_SCREEN_H
