#include "mineral_renderer.h"

MineralRenderer::MineralRenderer(const SpriteCatalog& sprites): sprites(sprites) {}

void MineralRenderer::collect(const std::vector<MineralSnapshot>& minerals,
                              uint16_t current_zone_id, const Camera& camera,
                              std::vector<Drawable>& world) const {
    for (const MineralSnapshot& mineral: minerals) {
        if (mineral.zone_id != current_zone_id) {
            continue;
        }
        if (mineral.hits_remaining == 0) {
            continue;
        }

        const float feet_x = static_cast<float>(mineral.pos_x) + 0.5f;
        const float feet_y = static_cast<float>(mineral.pos_y + 1);

        Drawable rock = sprites.make_static("farm/objects/rock.png", feet_x, feet_y, camera);
        world.push_back(rock);
    }
}

