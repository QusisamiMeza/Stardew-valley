#include "chest_panel.h"

#include <algorithm>
#include <string>

#include "../../constants.h"
#include "../render/style.h"

namespace {
constexpr int COLUMNS = 10;
}  // namespace

ChestPanel::ChestPanel(SDL2pp::Texture& panel, SDL2pp::Texture& close_icon,
                       const SlotPainter& slot_painter, TextRenderer& text):
        frame(panel, style::PANEL_CORNER, style::PANEL_STRETCH, SPRITE_SCALE),
        close_button(close_icon),
        slot_painter(slot_painter),
        text(text) {}

void ChestPanel::show(const ChestContents& received) { contents = received; }

void ChestPanel::close() {
    contents.reset();
    close_button.hide();
    slot_areas.clear();
}

bool ChestPanel::is_open() const { return contents.has_value(); }

void ChestPanel::draw(SDL2pp::Renderer& renderer) {
    if (!contents) {
        return;
    }

    const int count = static_cast<int>(contents->slots.size());
    const int rows = (count + COLUMNS - 1) / COLUMNS;
    const int width = 2 * style::PANEL_PADDING + COLUMNS * TILE_SCREEN_PX;
    const int height = 2 * style::PANEL_PADDING + style::PANEL_TITLE_GAP + rows * TILE_SCREEN_PX;

    const SDL2pp::Point view = renderer.GetOutputSize();
    const SDL2pp::Rect area((view.x - width) / 2, (view.y - height) / 2, width, height);
    frame.draw(renderer, area);
    close_button.draw(renderer, area);

    const std::string title = "Cofre";
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + style::PANEL_PADDING,
              style::BROWN);

    slot_areas.clear();
    for (int i = 0; i < count; ++i) {
        const SDL2pp::Rect dst(area.x + style::PANEL_PADDING + (i % COLUMNS) * TILE_SCREEN_PX,
                               area.y + style::PANEL_PADDING + style::PANEL_TITLE_GAP +
                                       (i / COLUMNS) * TILE_SCREEN_PX,
                               TILE_SCREEN_PX, TILE_SCREEN_PX);
        slot_areas.push_back(dst);
        slot_painter.draw(renderer, contents->slots[i], dst);
    }
}

bool ChestPanel::hit_close(int x, int y) const { return close_button.hit(x, y); }

std::optional<uint8_t> ChestPanel::slot_at(int x, int y) const {
    const auto area = std::find_if(
            slot_areas.begin(), slot_areas.end(),
            [x, y](const SDL2pp::Rect& rect) { return rect.Contains(SDL2pp::Point(x, y)); });
    if (area == slot_areas.end()) {
        return std::nullopt;
    }
    return static_cast<uint8_t>(area - slot_areas.begin());
}

WorldPoint ChestPanel::chest_position() const {
    return {contents.value().tile_x + 0.5f, contents.value().tile_y + 0.5f};
}
