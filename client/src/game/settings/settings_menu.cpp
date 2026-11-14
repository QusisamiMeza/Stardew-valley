#include "settings_menu.h"

#include <string>
#include <unordered_map>

#include "../../constants.h"

namespace {
constexpr int CORNER = 10;
constexpr int STRETCH = 16;
constexpr int SCALE = SPRITE_SCALE;

constexpr int PANEL_W = 360;
constexpr int PANEL_H = 240;
constexpr int BUTTON_W = 280;
constexpr int BUTTON_H = 48;
constexpr int BUTTON_SCALE = 2;
constexpr SDL_Color BROWN{60, 30, 10, 255};

constexpr int GEAR_SIZE = 44;
constexpr int GEAR_MARGIN = 12;

constexpr int ICON_SIZE = 32;
constexpr int MUSIC_ROW_Y = 170;
constexpr int MUSIC_ROW_MARGIN = 60;

const std::unordered_map<JoinStatus, std::string> STATUS_TEXT = {
        {JoinStatus::NOT_AUTHORIZED, "Solo el creador puede hacerlo"},
};
}  // namespace

SettingsMenu::SettingsMenu(SDL2pp::Texture& panel, SDL2pp::Texture& gear_icon,
                           SDL2pp::Texture& minus_icon, SDL2pp::Texture& plus_icon,
                           TextRenderer& text):
        panel(panel),
        gear_icon(gear_icon),
        minus_icon(minus_icon),
        plus_icon(plus_icon),
        text(text) {
    minus_icon.SetColorMod(BROWN.r, BROWN.g, BROWN.b);
    plus_icon.SetColorMod(BROWN.r, BROWN.g, BROWN.b);
}

void SettingsMenu::toggle() { opened = !opened; }
void SettingsMenu::close() { opened = false; }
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

void SettingsMenu::draw_panel(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area,
                              int scale) const {
    const int corner = CORNER * scale;
    // Columnas y filas: {origen en el PNG, tamaño en el PNG, origen en pantalla, tamaño en
    // pantalla}
    const int src_x[3] = {0, CORNER, CORNER + STRETCH};
    const int src_w[3] = {CORNER, STRETCH, CORNER};
    const int dst_x[3] = {area.x, area.x + corner, area.x + area.w - corner};
    const int dst_w[3] = {corner, area.w - 2 * corner, corner};

    const int src_y[3] = {0, CORNER, CORNER + STRETCH};
    const int src_h[3] = {CORNER, STRETCH, CORNER};
    const int dst_y[3] = {area.y, area.y + corner, area.y + area.h - corner};
    const int dst_h[3] = {corner, area.h - 2 * corner, corner};

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            renderer.Copy(panel, SDL2pp::Rect(src_x[col], src_y[row], src_w[col], src_h[row]),
                          SDL2pp::Rect(dst_x[col], dst_y[row], dst_w[col], dst_h[row]));
        }
    }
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

    draw_panel(renderer, area, SCALE);
    draw_panel(renderer, button, BUTTON_SCALE);

    renderer.SetDrawColor(120, 80, 40, 255);
    renderer.FillRect(button);

    const std::string title = "Codigo multijugador:";
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + 28, BROWN);
    text.draw("Activar", button.x + (button.w - text.width_of("Activar")) / 2,
              button.y + (button.h - text.height()) / 2, BROWN);

    if (!message.empty()) {
        text.draw(message, area.x + (area.w - text.width_of(message)) / 2, area.y + 130, BROWN);
    }

    const int row_y = area.y + MUSIC_ROW_Y;
    music_down = SDL2pp::Rect(area.x + MUSIC_ROW_MARGIN, row_y, ICON_SIZE, ICON_SIZE);
    music_up = SDL2pp::Rect(area.x + area.w - MUSIC_ROW_MARGIN - ICON_SIZE, row_y, ICON_SIZE,
                            ICON_SIZE);
    renderer.Copy(minus_icon, SDL2pp::NullOpt, music_down);
    renderer.Copy(plus_icon, SDL2pp::NullOpt, music_up);

    const std::string label = "Musica: " + std::to_string(music_level);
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
