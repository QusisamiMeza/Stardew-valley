#include "object_renderer.h"

#include <algorithm>
#include <string>
#include <unordered_map>

#include "../../constants.h"

namespace {
struct ObjectSprite {
    std::string id;
    bool on_ground = false;
    bool anchored_top_left = false;
};

const std::unordered_map<ItemType, ObjectSprite> OBJECT_SPRITE{
        {ItemType::CHEST, {"item_chest"}},
        {ItemType::BED, {"item_bed", true, true}},
        {ItemType::FURNITURE_TABLE, {"furniture_table"}},
        {ItemType::FURNITURE_CHAIR, {"furniture_chair"}},
        {ItemType::FURNITURE_LAMP, {"furniture_lamp"}},
        {ItemType::FURNITURE_RUG, {"furniture_rug", true}},
        {ItemType::FURNITURE_PLANT, {"furniture_plant"}},
        {ItemType::FURNITURE_PAINTING, {"furniture_painting"}},
        {ItemType::FURNITURE_VASE, {"furniture_vase"}},
        {ItemType::FURNITURE_BOX, {"furniture_box"}},
        {ItemType::FURNITURE_SIGN, {"furniture_sign"}},
        {ItemType::FURNITURE_SMALL_BENCH, {"furniture_bench"}},
        {ItemType::FURNITURE_DECORATION, {"furniture_deco"}},
        {ItemType::FURNITURE_SHRUB, {"furniture_shrub"}},
        {ItemType::FURNITURE_STATUE, {"furniture_statue"}},
};
}  // namespace

ObjectRenderer::ObjectRenderer(const SpriteCatalog& sprites): sprites(sprites) {}

void ObjectRenderer::collect(const std::vector<WorldObjectSnapshot>& objects,
                             uint16_t current_zone_id, const Camera& camera,
                             std::vector<Drawable>& world) const {
    for (const WorldObjectSnapshot& object: objects) {
        if (object.zone_id != current_zone_id) {
            continue;
        }

        const auto sprite = OBJECT_SPRITE.find(object.item_type);
        if (sprite == OBJECT_SPRITE.end()) {
            continue;
        }

        float feet_x = object.pos_x + 0.5f;
        float feet_y = object.pos_y + 1.0f;
        if (sprite->second.anchored_top_left) {
            const Layer image = sprites.frame(sprite->second.id);
            feet_x = object.pos_x + static_cast<float>(image.src.w) / (2.0f * TILE_SIZE);
            feet_y = object.pos_y + static_cast<float>(image.src.h) / TILE_SIZE;
        }

        Drawable drawable = sprites.make_static(sprite->second.id, feet_x, feet_y, camera);
        drawable.on_ground = sprite->second.on_ground;
        world.push_back(drawable);
    }
}

bool ObjectRenderer::is_chest_at(const std::vector<WorldObjectSnapshot>& objects,
                                 uint16_t current_zone_id, const WorldPoint& point) const {
    return std::any_of(objects.begin(), objects.end(), [&](const WorldObjectSnapshot& object) {
        return object.type == ObjectType::CHEST && object.zone_id == current_zone_id &&
               point.x >= object.pos_x && point.x < object.pos_x + 1.0f &&
               point.y >= object.pos_y && point.y < object.pos_y + 1.0f;
    });
}
