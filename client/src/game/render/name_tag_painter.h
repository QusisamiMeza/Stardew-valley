#ifndef NAME_TAG_PAINTER_H
#define NAME_TAG_PAINTER_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "text_renderer.h"

class NameTagPainter {
public:
    explicit NameTagPainter(TextRenderer& text);

    // top_center: punto de la pantalla donde arranca el nombre centrado
    void draw(const std::string& name, const SDL2pp::Point& top_center, bool is_local) const;

private:
    TextRenderer& text;
};

#endif  // NAME_TAG_PAINTER_H
