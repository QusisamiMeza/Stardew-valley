#include "enemy_renderer.h"

EnemyRenderer::EnemyRenderer(const SpriteCatalog& sprites): enemy_sprite(sprites) {}

void EnemyRenderer::collect(const std::vector<EnemySnapshot>& enemies, uint16_t current_zone_id,
                            const Camera& camera, uint32_t now, std::vector<Drawable>& world) {

    enemy_sprite.forget_missing(enemies);
    for (const EnemySnapshot& enemy: enemies) {
        if (enemy.zone_id != current_zone_id) {
            continue;
        }
        world.push_back(enemy_sprite.make_drawable(camera, enemy, now));
    }
}
