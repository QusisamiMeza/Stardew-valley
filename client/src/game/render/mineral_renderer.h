#ifndef MINERAL_RENDERER_H
#define MINERAL_RENDERER_H

#include <cstdint>
#include <vector>

#include "../sprites/sprite_catalog.h"
#include "messages/mineral_snapshot.h"

#include "camera.h"
#include "drawable.h"

class MineralRenderer {
public:
    explicit MineralRenderer(const SpriteCatalog& sprites);

    // Agrega los minerales de la zona actual a drawables
    void collect(const std::vector<MineralSnapshot>& minerals, uint16_t current_zone_id,
                 const Camera& camera, std::vector<Drawable>& world) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // MINERAL_RENDERER_H
