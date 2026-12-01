#ifndef TRAP_RENDERER_H
#define TRAP_RENDERER_H

#include <cstdint>
#include <vector>

#include "../sprites/sprite_catalog.h"
#include "../sprites/trap_sprite.h"
#include "messages/trap_snapshot.h"

#include "camera.h"
#include "drawable.h"

class TrapRenderer {
public:
    explicit TrapRenderer(const SpriteCatalog& sprites);

    // Agrega las trampas de la zona actual a drawables
    void collect(const std::vector<TrapSnapshot>& traps, uint16_t current_zone_id,
                 const Camera& camera, std::vector<Drawable>& world) const;

private:
    TrapSprite trap_sprite;
};

#endif  // TRAP_RENDERER_H
