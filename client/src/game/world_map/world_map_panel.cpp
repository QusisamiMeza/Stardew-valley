#include "world_map_panel.h"

#include <string>

namespace {
constexpr int PADDING = 32;
constexpr int PANEL_MARGIN = 45;
constexpr int BUTTON_SIZE = 44;
constexpr int BUTTON_X = 68;
constexpr int BUTTON_BOTTOM = 12;
constexpr SDL_Color BROWN{60, 30, 10, 255};
}  // namespace

WorldMapPanel::WorldMapPanel(SDL2pp::Texture& sheet, SDL2pp::Texture& button_icon,
                             SDL2pp::Texture& close_icon, TextRenderer& text):
        sheet(sheet), button_icon(button_icon), close_button(close_icon), text(text) {}

void WorldMapPanel::open() { opened = true; }

void WorldMapPanel::close() {
    opened = false;
    close_button.hide();
}

bool WorldMapPanel::is_open() const { return opened; }

void WorldMapPanel::draw(SDL2pp::Renderer& renderer) {
    const SDL2pp::Point view = renderer.GetOutputSize();
    button = SDL2pp::Rect(BUTTON_X, view.y - BUTTON_SIZE - BUTTON_BOTTOM, BUTTON_SIZE, BUTTON_SIZE);
    renderer.Copy(button_icon, SDL2pp::NullOpt, button);

    if (!opened) {
        return;
    }

    const SDL2pp::Rect area(PANEL_MARGIN, PANEL_MARGIN, view.x - 2 * PANEL_MARGIN,
                            view.y - 2 * PANEL_MARGIN);
    renderer.Copy(sheet, SDL2pp::NullOpt, area);
    close_button.draw(renderer, area);

    const std::string title = "Mapa";
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + PADDING, BROWN);
}

bool WorldMapPanel::hit_button(int x, int y) const { return button.Contains(SDL2pp::Point(x, y)); }

bool WorldMapPanel::hit_close(int x, int y) const { return close_button.hit(x, y); }
