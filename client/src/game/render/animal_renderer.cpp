#include "animal_renderer.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float EMOTE_HEIGHT = 1.0f;
}

AnimalRenderer::AnimalRenderer(const SpriteCatalog& sprites):
        sprites(sprites), animal_sprite(sprites) {}

void AnimalRenderer::collect(const std::vector<AnimalSnapshot>& animals, const Camera& camera,
                             std::vector<Drawable>& world, std::vector<Drawable>& overlays) const {
    for (const AnimalSnapshot& animal: animals) {
        if (animal.type == AnimalType::NONE) {
            continue;
        }
        world.push_back(animal_sprite.make_drawable(camera, animal));

        if (animal.is_ready) {
            const float feet_x = animal.pos_x + 0.5f;
            const float feet_y = animal.pos_y + 1.0f;
            overlays.push_back(sprites.make_static("emote_exclamation", feet_x,
                                                   feet_y - EMOTE_HEIGHT, camera));
        }
    }
}

bool AnimalRenderer::is_animal_at(const std::vector<AnimalSnapshot>& animals,
                                  const WorldPoint& point) const {
    const int tile_x = static_cast<int>(std::floor(point.x));
    const int tile_y = static_cast<int>(std::floor(point.y));
    return std::any_of(animals.begin(), animals.end(), [tile_x, tile_y](const AnimalSnapshot& a) {
        return a.type != AnimalType::NONE && static_cast<int>(a.pos_x) == tile_x &&
               static_cast<int>(a.pos_y) == tile_y;
    });
}
