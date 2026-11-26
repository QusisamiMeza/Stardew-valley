#ifndef CHEST_PANEL_H
#define CHEST_PANEL_H

#include <cstdint>
#include <optional>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../render/close_button.h"
#include "../render/nine_slice.h"
#include "../render/slot_painter.h"
#include "../render/text_renderer.h"
#include "../render/world_point.h"
#include "messages/chest_contents.h"

class ChestPanel {
public:
    ChestPanel(SDL2pp::Texture& panel, SDL2pp::Texture& close_icon, const SlotPainter& slot_painter,
               TextRenderer& text);

    void show(const ChestContents& received);
    void close();
    bool is_open() const;
    void draw(SDL2pp::Renderer& renderer);
    bool hit_close(int x, int y) const;
    std::optional<uint8_t> slot_at(int x, int y) const;
    WorldPoint chest_position() const;

private:
    NineSlice frame;
    CloseButton close_button;
    const SlotPainter& slot_painter;
    TextRenderer& text;

    std::optional<ChestContents> contents;
    std::vector<SDL2pp::Rect> slot_areas;
};

#endif  // CHEST_PANEL_H
