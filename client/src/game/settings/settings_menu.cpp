#include "settings_menu.h"

#include <string>
#include <unordered_map>

#include "../../constants.h"

namespace {
constexpr int CORNER = 10;
constexpr int STRETCH = 16;
constexpr int SCALE = SPRITE_SCALE;

constexpr int PANEL_W = 360;
constexpr int PANEL_H = 360;
constexpr int BUTTON_W = 280;
constexpr int BUTTON_H = 48;
constexpr int BUTTON_SCALE = 2;
constexpr SDL_Color BROWN{60, 30, 10, 255};

constexpr int GEAR_SIZE = 44;
constexpr int GEAR_MARGIN = 12;

constexpr int ICON_SIZE = 32;
constexpr int MUSIC_ROW_Y = 170;
constexpr int SOUND_EFFECTS_ROW_Y = 220;
constexpr int VOLUME_ROW_MARGIN = 60;

constexpr int SLOT_CORNER = 1;
constexpr int SLOT_STRETCH = 14;
constexpr int SLOT_SCALE = 3;

constexpr int EXIT_ROW_Y = 280;

const std::unordered_map<JoinStatus, std::string> STATUS_TEXT = {
        {JoinStatus::NOT_AUTHORIZED, "Solo el creador puede hacerlo"},
};
}  // namespace

SettingsMenu::SettingsMenu(SDL2pp::Texture& panel, SDL2pp::Texture& gear_icon,
                           SDL2pp::Texture& minus_icon, SDL2pp::Texture& plus_icon,
                           SDL2pp::Texture& slot_frame, SDL2pp::Texture& close_icon,
                           TextRenderer& text):
        panel(panel),
        gear_icon(gear_icon),
        text(text),
        minus_icon(minus_icon),
        plus_icon(plus_icon),
        slot_frame(slot_frame),
        panel_frame(panel, CORNER, STRETCH, SCALE),
        button_frame(slot_frame, SLOT_CORNER, SLOT_STRETCH, SLOT_SCALE),
        close_button(close_icon) {
    minus_icon.SetColorMod(BROWN.r, BROWN.g, BROWN.b);
    plus_icon.SetColorMod(BROWN.r, BROWN.g, BROWN.b);
}

void SettingsMenu::toggle() {
    opened = !opened;
    if (!opened) {
        close_button.hide();
    }
}

void SettingsMenu::close() {
    opened = false;
    close_button.hide();
}

bool SettingsMenu::is_open() const { return opened; }

bool SettingsMenu::hit_multiplayer_button(int x, int y) const {
    return opened && x >= button.x && x < button.x + button.w && y >= button.y &&
           y < button.y + button.h;
}

void SettingsMenu::show_multiplayer_status(const MultiplayerStatus& status) {
    if (status.status == JoinStatus::SUCCESS) {
        message = status.invite_code;
        return;
    }
    const auto it = STATUS_TEXT.find(status.status);
    message = it != STATUS_TEXT.end() ? it->second : "No se pudo activar el multijugador";
}

void SettingsMenu::draw(SDL2pp::Renderer& renderer) {

    const SDL2pp::Point view = renderer.GetOutputSize();
    gear = SDL2pp::Rect(GEAR_MARGIN, view.y - GEAR_SIZE - GEAR_MARGIN, GEAR_SIZE, GEAR_SIZE);
    renderer.Copy(gear_icon, SDL2pp::NullOpt, gear);

    if (!opened) {
        return;
    }

    const SDL2pp::Rect area((view.x - PANEL_W) / 2, (view.y - PANEL_H) / 2, PANEL_W, PANEL_H);
    button = SDL2pp::Rect(area.x + (PANEL_W - BUTTON_W) / 2, area.y + 70, BUTTON_W, BUTTON_H);

    panel_frame.draw(renderer, area);
    close_button.draw(renderer, area);
    button_frame.draw(renderer, button);

    const std::string title = "Codigo multijugador:";
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + 28, BROWN);
    const std::string& button_text = message.empty() ? "Activar" : message;
    text.draw(button_text, button.x + (button.w - text.width_of(button_text)) / 2,
              button.y + (button.h - text.height()) / 2, BROWN);

    draw_volume_row(renderer, area, area.y + MUSIC_ROW_Y, "Musica: " + std::to_string(music_level),
                    music_down, music_up);
    draw_volume_row(renderer, area, area.y + SOUND_EFFECTS_ROW_Y,
                    "Efectos: " + std::to_string(sound_effects_level), sound_effects_down,
                    sound_effects_up);

    exit_button = SDL2pp::Rect(area.x + (PANEL_W - BUTTON_W) / 2, area.y + EXIT_ROW_Y, BUTTON_W,
                               BUTTON_H);
    button_frame.draw(renderer, exit_button);
    const std::string exit_text = "Salir del juego";

    text.draw(exit_text, exit_button.x + (exit_button.w - text.width_of(exit_text)) / 2,
              exit_button.y + (exit_button.h - text.height()) / 2, BROWN);
}

void SettingsMenu::draw_volume_row(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area, int row_y,
                                   const std::string& label, SDL2pp::Rect& down, SDL2pp::Rect& up) {
    down = SDL2pp::Rect(area.x + VOLUME_ROW_MARGIN, row_y, ICON_SIZE, ICON_SIZE);
    up = SDL2pp::Rect(area.x + area.w - VOLUME_ROW_MARGIN - ICON_SIZE, row_y, ICON_SIZE, ICON_SIZE);
    renderer.Copy(minus_icon, SDL2pp::NullOpt, down);
    renderer.Copy(plus_icon, SDL2pp::NullOpt, up);
    text.draw(label, area.x + (area.w - text.width_of(label)) / 2,
              row_y + (ICON_SIZE - text.height()) / 2, BROWN);
}

bool SettingsMenu::hit_gear(int x, int y) const {
    return x >= gear.x && x < gear.x + gear.w && y >= gear.y && y < gear.y + gear.h;
}

void SettingsMenu::set_music_level(int level) { music_level = level; }

bool SettingsMenu::hit_music_down(int x, int y) const {
    return opened && x >= music_down.x && x < music_down.x + music_down.w && y >= music_down.y &&
           y < music_down.y + music_down.h;
}

bool SettingsMenu::hit_music_up(int x, int y) const {
    return opened && x >= music_up.x && x < music_up.x + music_up.w && y >= music_up.y &&
           y < music_up.y + music_up.h;
}

void SettingsMenu::set_sound_effects_level(int level) { sound_effects_level = level; }

bool SettingsMenu::hit_sound_effects_down(int x, int y) const {
    return opened && x >= sound_effects_down.x && x < sound_effects_down.x + sound_effects_down.w &&
           y >= sound_effects_down.y && y < sound_effects_down.y + sound_effects_down.h;
}

bool SettingsMenu::hit_sound_effects_up(int x, int y) const {
    return opened && x >= sound_effects_up.x && x < sound_effects_up.x + sound_effects_up.w &&
           y >= sound_effects_up.y && y < sound_effects_up.y + sound_effects_up.h;
}

bool SettingsMenu::hit_close(int x, int y) const { return close_button.hit(x, y); }

bool SettingsMenu::hit_exit(int x, int y) const {
    return opened && x >= exit_button.x && x < exit_button.x + exit_button.w &&
           y >= exit_button.y && y < exit_button.y + exit_button.h;
}
