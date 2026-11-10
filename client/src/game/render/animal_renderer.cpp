#include "animal_renderer.h"

#include <string>
#include <unordered_map>

namespace {

// Que producto se muestra cuando el animal esta listo.
const std::unordered_map<AnimalType, std::string> PRODUCT_ICON{
        {AnimalType::COW, "product_milk"},
        {AnimalType::HEN, "product_egg"},
};

// A que altura (en tiles, sobre los pies) flota el ícono: depende del tamaño del animal.
const std::unordered_map<AnimalType, float> ICON_HEIGHT{
        {AnimalType::COW, 1.4f},
        {AnimalType::HEN, 0.8f},
};

}  // namespace

AnimalRenderer::AnimalRenderer(const SpriteCatalog& sprites):
        sprites(sprites), animal_sprite(sprites) {}

void AnimalRenderer::collect(const std::vector<AnimalSnapshot>& animals, const Camera& camera,
                             uint32_t now, std::vector<Drawable>& world,
                             std::vector<Drawable>& overlays) {
    for (const AnimalSnapshot& animal: animals) {
        if (animal.type == AnimalType::NONE) {
            continue;
        }

        world.push_back(animal_sprite.make_drawable(camera, animal, now));

        if (animal.is_ready) {
            overlays.push_back(sprites.make_static(PRODUCT_ICON.at(animal.type), animal.pos_x,
                                                   animal.pos_y - ICON_HEIGHT.at(animal.type),
                                                   camera));
        }
    }
}
