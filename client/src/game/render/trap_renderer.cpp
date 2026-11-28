#include "trap_renderer.h"

TrapRenderer::TrapRenderer(const SpriteCatalog& sprites): trap_sprite(sprites) {}

void TrapRenderer::collect(const std::vector<TrapSnapshot>& traps, uint16_t current_zone_id,
                           const Camera& camera, std::vector<Drawable>& world) const {
    for (const TrapSnapshot& trap: traps) {
        if (trap.zone_id != current_zone_id) {
            continue;
        }

        if (trap.type == TrapType::FLAMETHROWER && !trap.active) {
            continue;
        }

        world.push_back(trap_sprite.make_drawable(camera, trap));
    }
}
