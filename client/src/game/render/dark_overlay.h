#ifndef DARK_OVERLAY_H
#define DARK_OVERLAY_H

#include <SDL2pp/SDL2pp.hh>

class DarkOverlay {
public:
    void draw(SDL2pp::Renderer& renderer) const;
};

#endif  // DARK_OVERLAY_H
