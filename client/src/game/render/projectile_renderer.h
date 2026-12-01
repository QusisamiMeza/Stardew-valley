#ifndef PROJECTILE_RENDERER_H
#define PROJECTILE_RENDERER_H

#include <cstdint>
#include <vector>

#include "../sprites/sprite_catalog.h"
#include "messages/projectile_snapshot.h"

#include "camera.h"
#include "drawable.h"

class ProjectileRenderer {
public:
    explicit ProjectileRenderer(const SpriteCatalog& sprites);

    // Agrega los proyectiles de la zona actual a drawables
    void collect(const std::vector<ProjectileSnapshot>& projectiles, uint16_t current_zone_id,
                 const Camera& camera, std::vector<Drawable>& world) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // PROJECTILE_RENDERER_H
