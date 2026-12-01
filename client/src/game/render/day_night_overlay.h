#ifndef DAY_NIGHT_OVERLAY_H
#define DAY_NIGHT_OVERLAY_H

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "map/zone.h"

class DayNightOverlay {
public:
    // Oscurece segun la hora, solo en zonas al aire libre
    void draw(SDL2pp::Renderer& renderer, uint16_t minute_of_day, ZoneType zone) const;

private:
    uint8_t alpha_for(uint16_t minute_of_day) const;
};

#endif  // DAY_NIGHT_OVERLAY_H
