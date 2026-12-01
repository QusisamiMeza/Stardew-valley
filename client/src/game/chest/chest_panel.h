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

    // Abre el panel con el contenido que mando el server
    void show(const ChestContents& received);
    // Cierra el panel
    void close();
    // true si el panel esta abierto
    bool is_open() const;
    // Dibuja el panel si esta abierto
    void draw(SDL2pp::Renderer& renderer);
    // true si el click cae en la X
    bool hit_close(int x, int y) const;
    // Casillero del cofre bajo el punto, nullopt si no hay
    std::optional<uint8_t> slot_at(int x, int y) const;
    // Posicion en el mundo del cofre abierto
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
