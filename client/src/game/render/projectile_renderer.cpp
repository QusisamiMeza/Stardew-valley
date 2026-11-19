#include "projectile_renderer.h"

#include <string>
#include <unordered_map>

#include "../../constants.h"

namespace {

constexpr float FLAME_WIDTH_TILES = 0.5f;

const std::unordered_map<ProjectileType, std::string> SPRITE_OF{
        {ProjectileType::BLUE_FLAME, "flame_blue"},
        {ProjectileType::GREEN_FLAME, "flame_blue"},
};

const std::unordered_map<ProjectileType, SDL_Color> TINTS{
        {ProjectileType::GREEN_FLAME, {120, 255, 120, 255}},
};

}  // namespace

ProjectileRenderer::ProjectileRenderer(const SpriteCatalog& sprites): sprites(sprites) {}

void ProjectileRenderer::collect(const std::vector<ProjectileSnapshot>& projectiles,
                                 uint16_t current_zone_id, const Camera& camera,
                                 std::vector<Drawable>& world) const {
    for (const ProjectileSnapshot& projectile: projectiles) {
        if (projectile.zone_id != current_zone_id) {
            continue;
        }

        Layer layer = sprites.frame(SPRITE_OF.at(projectile.type));

        const float natural_w = static_cast<float>(layer.src.w * SPRITE_SCALE);
        layer.scale = (FLAME_WIDTH_TILES * TILE_SCREEN_PX) / natural_w;

        const auto tint = TINTS.find(projectile.type);
        if (tint != TINTS.end()) {
            layer.tint = tint->second;
        }

        const int width = static_cast<int>(layer.src.w * SPRITE_SCALE * layer.scale);
        const int height = static_cast<int>(layer.src.h * SPRITE_SCALE * layer.scale);

        const SDL2pp::Point center = camera.world_to_screen(projectile.pos_x, projectile.pos_y);

        Drawable d;
        d.sort_y = projectile.pos_y;
        d.dst = SDL2pp::Rect(center.x - width / 2, center.y - height / 2, width, height);
        d.layers.push_back(layer);
        world.push_back(d);
    }
}
