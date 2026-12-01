#ifndef SETTINGS_MENU_H
#define SETTINGS_MENU_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../render/close_button.h"
#include "../render/menu_button.h"
#include "../render/nine_slice.h"
#include "../render/text_renderer.h"
#include "messages/multiplayer_status.h"

class SettingsMenu {
public:
    SettingsMenu(SDL2pp::Texture& panel, SDL2pp::Texture& gear_icon, SDL2pp::Texture& minus_icon,
                 SDL2pp::Texture& plus_icon, SDL2pp::Texture& slot_frame,
                 SDL2pp::Texture& close_icon, TextRenderer& text);

    void toggle();
    void close();
    bool is_open() const;

    void draw(SDL2pp::Renderer& renderer);
    void show_multiplayer_status(const MultiplayerStatus& status);
    void set_music_level(int level);
    void set_sound_effects_level(int level);

    bool hit_gear(int x, int y) const;
    bool hit_close(int x, int y) const;
    bool hit_multiplayer_button(int x, int y) const;
    bool hit_exit(int x, int y) const;
    bool hit_music_down(int x, int y) const;
    bool hit_music_up(int x, int y) const;
    bool hit_sound_effects_down(int x, int y) const;
    bool hit_sound_effects_up(int x, int y) const;

private:
    SDL2pp::Texture& gear_icon;
    SDL2pp::Texture& minus_icon;
    SDL2pp::Texture& plus_icon;
    TextRenderer& text;
    NineSlice panel_frame;
    CloseButton close_button;
    MenuButton multiplayer_button;
    MenuButton exit_button;

    bool opened = false;
    int music_level = 0;
    int sound_effects_level = 0;

    // Dónde quedó cada elemento en el último draw, para los hit_*
    SDL2pp::Rect gear;
    SDL2pp::Rect music_down;
    SDL2pp::Rect music_up;
    SDL2pp::Rect sound_effects_down;
    SDL2pp::Rect sound_effects_up;

    void draw_volume_row(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area, int row_y,
                         const std::string& label, SDL2pp::Rect& down, SDL2pp::Rect& up);
};

#endif  // SETTINGS_MENU_H
