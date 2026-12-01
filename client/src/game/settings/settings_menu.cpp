#include "settings_menu.h"

#include <string>
#include <unordered_map>

#include "../../constants.h"
#include "../render/style.h"

namespace {
constexpr int SCALE = SPRITE_SCALE;

constexpr int PANEL_W = 360;
constexpr int PANEL_H = 360;
constexpr int BUTTON_W = 280;
constexpr int BUTTON_H = 48;

constexpr int GEAR_SIZE = 44;
constexpr int GEAR_MARGIN = 12;

constexpr int ICON_SIZE = 32;
constexpr int MUSIC_ROW_Y = 170;
constexpr int SOUND_EFFECTS_ROW_Y = 220;
constexpr int VOLUME_ROW_MARGIN = 60;

constexpr int TITLE_Y = 28;
constexpr int MULTIPLAYER_ROW_Y = 70;
constexpr int EXIT_ROW_Y = 280;

constexpr char DEFAULT_MULTIPLAYER_LABEL[] = "Activar";

const std::unordered_map<JoinStatus, std::string> STATUS_TEXT = {
        {JoinStatus::NOT_AUTHORIZED, "Solo el creador puede hacerlo"},
};
}  // namespace

SettingsMenu::SettingsMenu(SDL2pp::Texture& panel, SDL2pp::Texture& gear_icon,
                           SDL2pp::Texture& minus_icon, SDL2pp::Texture& plus_icon,
                           SDL2pp::Texture& slot_frame, SDL2pp::Texture& close_icon,
                           TextRenderer& text):
        gear_icon(gear_icon),
        minus_icon(minus_icon),
        plus_icon(plus_icon),
        text(text),
        panel_frame(panel, style::PANEL_CORNER, style::PANEL_STRETCH, SCALE),
        close_button(close_icon),
        multiplayer_button(slot_frame, text, DEFAULT_MULTIPLAYER_LABEL, style::BROWN),
        exit_button(slot_frame, text, "Salir del juego", style::BROWN) {
    minus_icon.SetColorMod(style::BROWN.r, style::BROWN.g, style::BROWN.b);
    plus_icon.SetColorMod(style::BROWN.r, style::BROWN.g, style::BROWN.b);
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

void SettingsMenu::show_multiplayer_status(const MultiplayerStatus& status) {
    if (status.status == JoinStatus::SUCCESS) {
        multiplayer_button.set_label(status.invite_code);
        return;
    }
    const auto it = STATUS_TEXT.find(status.status);
    multiplayer_button.set_label(it != STATUS_TEXT.end() ? it->second :
                                                           "No se pudo activar el multijugador");
}

void SettingsMenu::draw(SDL2pp::Renderer& renderer) {
    const SDL2pp::Point view = renderer.GetOutputSize();
    gear = SDL2pp::Rect(GEAR_MARGIN, view.y - GEAR_SIZE - GEAR_MARGIN, GEAR_SIZE, GEAR_SIZE);
    renderer.Copy(gear_icon, SDL2pp::NullOpt, gear);

    if (!opened) {
        return;
    }

    const SDL2pp::Rect area((view.x - PANEL_W) / 2, (view.y - PANEL_H) / 2, PANEL_W, PANEL_H);
    const int button_x = area.x + (PANEL_W - BUTTON_W) / 2;

    panel_frame.draw(renderer, area);
    close_button.draw(renderer, area);

    const std::string title = "Codigo multijugador:";
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + TITLE_Y, style::BROWN);
    multiplayer_button.draw(renderer,
                            SDL2pp::Rect(button_x, area.y + MULTIPLAYER_ROW_Y, BUTTON_W, BUTTON_H));

    draw_volume_row(renderer, area, area.y + MUSIC_ROW_Y, "Musica: " + std::to_string(music_level),
                    music_down, music_up);
    draw_volume_row(renderer, area, area.y + SOUND_EFFECTS_ROW_Y,
                    "Efectos: " + std::to_string(sound_effects_level), sound_effects_down,
                    sound_effects_up);

    exit_button.draw(renderer, SDL2pp::Rect(button_x, area.y + EXIT_ROW_Y, BUTTON_W, BUTTON_H));
}

void SettingsMenu::draw_volume_row(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area, int row_y,
                                   const std::string& label, SDL2pp::Rect& down, SDL2pp::Rect& up) {
    down = SDL2pp::Rect(area.x + VOLUME_ROW_MARGIN, row_y, ICON_SIZE, ICON_SIZE);
    up = SDL2pp::Rect(area.x + area.w - VOLUME_ROW_MARGIN - ICON_SIZE, row_y, ICON_SIZE, ICON_SIZE);
    renderer.Copy(minus_icon, SDL2pp::NullOpt, down);
    renderer.Copy(plus_icon, SDL2pp::NullOpt, up);
    text.draw(label, area.x + (area.w - text.width_of(label)) / 2,
              row_y + (ICON_SIZE - text.height()) / 2, style::BROWN);
}

void SettingsMenu::set_music_level(int level) { music_level = level; }

void SettingsMenu::set_sound_effects_level(int level) { sound_effects_level = level; }

bool SettingsMenu::hit_gear(int x, int y) const { return gear.Contains(x, y); }

bool SettingsMenu::hit_close(int x, int y) const { return close_button.hit(x, y); }

bool SettingsMenu::hit_multiplayer_button(int x, int y) const {
    return opened && multiplayer_button.contains(x, y);
}

bool SettingsMenu::hit_exit(int x, int y) const { return opened && exit_button.contains(x, y); }

bool SettingsMenu::hit_music_down(int x, int y) const {
    return opened && music_down.Contains(x, y);
}

bool SettingsMenu::hit_music_up(int x, int y) const { return opened && music_up.Contains(x, y); }

bool SettingsMenu::hit_sound_effects_down(int x, int y) const {
    return opened && sound_effects_down.Contains(x, y);
}

bool SettingsMenu::hit_sound_effects_up(int x, int y) const {
    return opened && sound_effects_up.Contains(x, y);
}
