#ifndef TRAP_SPRITE_H
#define TRAP_SPRITE_H

#include <cstdint>

#include "../render/camera.h"
#include "../render/drawable.h"
#include "messages/trap_snapshot.h"

#include "sprite_catalog.h"

class TrapSprite {
private:
    const SpriteCatalog& sprites;

    Drawable make_spikes(const Camera& camera, const TrapSnapshot& trap) const;
    Drawable make_flame(const Camera& camera, const TrapSnapshot& trap) const;

    static int flame_frame(const TrapSnapshot& trap);
    static uint32_t time_since_phase_start_ms(const TrapSnapshot& trap);

public:
    explicit TrapSprite(const SpriteCatalog& sprites);

    // Sprite de la trampa segun su fase
    Drawable make_drawable(const Camera& camera, const TrapSnapshot& trap) const;
};

#endif  // TRAP_SPRITE_H
