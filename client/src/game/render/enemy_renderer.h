#ifndef ENEMY_RENDERER_H
#define ENEMY_RENDERER_H

#include <cstdint>
#include <vector>

#include "../sprites/enemy_sprite.h"
#include "../sprites/sprite_catalog.h"
#include "messages/enemy_snapshot.h"

#include "camera.h"
#include "drawable.h"

class EnemyRenderer {
public:
    explicit EnemyRenderer(const SpriteCatalog& sprites);

    // Agrega los enemigos de la zona actual a drawables
    void collect(const std::vector<EnemySnapshot>& enemies, uint16_t current_zone_id,
                 const Camera& camera, uint32_t now, std::vector<Drawable>& world);

private:
    EnemySprite enemy_sprite;
};

#endif  // ENEMY_RENDERER_H
