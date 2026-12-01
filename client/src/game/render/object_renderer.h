#ifndef OBJECT_RENDERER_H
#define OBJECT_RENDERER_H

#include <cstdint>
#include <vector>

#include "../sprites/sprite_catalog.h"
#include "messages/world_object_snapshot.h"

#include "camera.h"
#include "drawable.h"

class ObjectRenderer {
public:
    explicit ObjectRenderer(const SpriteCatalog& sprites);

    // Agrega los objetos colocados en la zona actual a drawables
    void collect(const std::vector<WorldObjectSnapshot>& objects, uint16_t current_zone_id,
                 const Camera& camera, std::vector<Drawable>& world) const;

    // true si hay un cofre colocado en point
    bool is_chest_at(const std::vector<WorldObjectSnapshot>& objects, uint16_t current_zone_id,
                     const WorldPoint& point) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // OBJECT_RENDERER_H
