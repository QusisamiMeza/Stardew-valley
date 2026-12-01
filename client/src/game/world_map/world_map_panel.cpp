#include "world_map_panel.h"

#include <algorithm>
#include <string>

#include "../render/style.h"

namespace {
constexpr int PANEL_MARGIN = 20;
constexpr int TITLE_GAP = 28;
constexpr int BUTTON_SIZE = 44;
constexpr int BUTTON_X = 68;
constexpr int BUTTON_BOTTOM = 12;
}  // namespace

WorldMapPanel::WorldMapPanel(SDL2pp::Texture& sheet, SDL2pp::Texture& button_icon,
                             SDL2pp::Texture& close_icon, TextRenderer& text,
                             TextureManager& textures, const WorldMapData& data,
                             const MapPlayerPainter& player_painter,
                             const MapLandmarkPainter& landmark_painter):
        sheet(sheet),
        button_icon(button_icon),
        close_button(close_icon),
        text(text),
        textures(textures),
        data(data),
        player_painter(player_painter),
        landmark_painter(landmark_painter) {}

void WorldMapPanel::open() { opened = true; }

void WorldMapPanel::close() {
    opened = false;
    close_button.hide();
}

bool WorldMapPanel::is_open() const { return opened; }

void WorldMapPanel::draw(SDL2pp::Renderer& renderer, const std::vector<PlayerSnapshot>& players) {
    const SDL2pp::Point view = renderer.GetOutputSize();
    button = SDL2pp::Rect(BUTTON_X, view.y - BUTTON_SIZE - BUTTON_BOTTOM, BUTTON_SIZE, BUTTON_SIZE);
    renderer.Copy(button_icon, SDL2pp::NullOpt, button);

    if (!opened) {
        return;
    }

    const SDL2pp::Point map_size = fitted_map_size(view);
    const int w = map_size.x + 2 * style::PANEL_PADDING;
    const int h = map_size.y + 2 * style::PANEL_PADDING + TITLE_GAP;
    const SDL2pp::Rect area((view.x - w) / 2, (view.y - h) / 2, w, h);

    draw_sheet(renderer, area);
    close_button.draw(renderer, area);

    const std::string title = "Mapa";
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + style::PANEL_PADDING,
              style::BROWN);
    draw_image(renderer, players,
               SDL2pp::Rect(area.x + style::PANEL_PADDING,
                            area.y + style::PANEL_PADDING + TITLE_GAP, map_size.x, map_size.y));
}

bool WorldMapPanel::hit_button(int x, int y) const { return button.Contains(SDL2pp::Point(x, y)); }

bool WorldMapPanel::hit_close(int x, int y) const { return close_button.hit(x, y); }

SDL2pp::Point WorldMapPanel::fitted_map_size(const SDL2pp::Point& view) {
    const int max_w = view.x - 2 * (PANEL_MARGIN + style::PANEL_PADDING);
    const int max_h = view.y - 2 * (PANEL_MARGIN + style::PANEL_PADDING) - TITLE_GAP;
    if (data.image_path().empty()) {
        return SDL2pp::Point(max_w, max_h);
    }

    const SDL2pp::Point size = textures.load(data.image_path()).GetSize();
    const float scale =
            std::min(static_cast<float>(max_w) / size.x, static_cast<float>(max_h) / size.y);
    return SDL2pp::Point(static_cast<int>(size.x * scale), static_cast<int>(size.y * scale));
}

void WorldMapPanel::draw_sheet(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area) {
    if (area.w >= area.h) {
        renderer.Copy(sheet, SDL2pp::NullOpt, area);
        return;
    }

    const SDL2pp::Rect unrotated(area.x + (area.w - area.h) / 2, area.y + (area.h - area.w) / 2,
                                 area.h, area.w);
    renderer.Copy(sheet, SDL2pp::NullOpt, unrotated, 90.0);
}

void WorldMapPanel::draw_image(SDL2pp::Renderer& renderer,
                               const std::vector<PlayerSnapshot>& players,
                               const SDL2pp::Rect& dst) {
    if (data.image_path().empty()) {
        text.draw_centered("Este mapa no tiene imagen", dst, style::BROWN);
        return;
    }
    SDL2pp::Texture& image = textures.load(data.image_path());
    renderer.Copy(image, SDL2pp::NullOpt, dst);
    landmark_painter.draw(renderer, dst, image.GetSize());
    player_painter.draw(renderer, players, dst, image.GetSize());
}
