#include "animal_renderer.h"

#include <algorithm>
#include <cmath>

AnimalRenderer::AnimalRenderer(const SpriteCatalog& sprites): animal_sprite(sprites) {}

void AnimalRenderer::collect(const std::vector<AnimalSnapshot>& animals, const Camera& camera,
                             std::vector<Drawable>& world) const {
    for (const AnimalSnapshot& animal: animals) {
        if (animal.type == AnimalType::NONE) {
            continue;
        }
        world.push_back(animal_sprite.make_drawable(camera, animal));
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
