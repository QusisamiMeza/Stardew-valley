#ifndef CHEST_PANEL_H
#define CHEST_PANEL_H

#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "../render/close_button.h"
#include "../render/nine_slice.h"
#include "../render/slot_painter.h"
#include "../render/text_renderer.h"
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

private:
    NineSlice frame;
    CloseButton close_button;
    const SlotPainter& slot_painter;
    TextRenderer& text;
    std::optional<ChestContents> contents;
};

#endif  // CHEST_PANEL_H
