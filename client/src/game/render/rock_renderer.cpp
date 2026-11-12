#include "rock_renderer.h"

#include <map>
#include <string>

namespace {
// Diccionario en vez de switch (convención del proyecto).
// Se usa std::map porque ObjectType es un enum class sin std::hash.
const std::map<ObjectType, std::string> ROCK_SPRITE{
        {ObjectType::ROCK_COAL, "ore_coal"},
        {ObjectType::ROCK_LAPIS, "ore_lapis"},
        {ObjectType::ROCK_SILVER, "ore_silver"},
        {ObjectType::ROCK_GOLD, "ore_gold"},
};
}  // namespace

RockRenderer::RockRenderer(const SpriteCatalog& sprites): sprites(sprites) {}

void RockRenderer::collect(const std::vector<WorldObjectSnapshot>& objects, const Camera& camera,
                           std::vector<Drawable>& world) const {
    for (const WorldObjectSnapshot& object: objects) {
        const auto sprite = ROCK_SPRITE.find(object.type);
        if (sprite == ROCK_SPRITE.end()) {
            continue;  // cofres, camas, etc.: no son de este renderer
        }
        const float feet_x = object.pos_x + 0.5f;
        const float feet_y = object.pos_y + 1.0f;
        world.push_back(sprites.make_static(sprite->second, feet_x, feet_y, camera));
    }
}
