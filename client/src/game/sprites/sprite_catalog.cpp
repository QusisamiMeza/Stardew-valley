#include "sprite_catalog.h"

#include <array>
#include <stdexcept>

#include "../../constants.h"

namespace {
const std::unordered_map<EnemyAction, EnemyActionDef> VAMPIRE_ACTIONS{
        {EnemyAction::IDLE, {"sprites/enemies/Vampire/enemies-vampire_idle.png", 32, 32, 6}},
        {EnemyAction::MOVE, {"sprites/enemies/Vampire/enemies-vampire_movement.png", 32, 32, 8}},
        {EnemyAction::ATTACK, {"sprites/enemies/Vampire/enemies-vampire_attack.png", 32, 32, 16}},
        {EnemyAction::HURT, {"sprites/enemies/Vampire/enemies-vampire_take_damage.png", 32, 32, 5}},
        {EnemyAction::DEATH, {"sprites/enemies/Vampire/enemies-vampire_death.png", 32, 32, 14}},
};
}  // namespace

SpriteCatalog::SpriteCatalog(TextureManager& textures):
        textures(textures),
        defs{
                {"ground",
                 {"sprites/tiles/empty.png", 16, 16, 0,
                  0}},  // (suelo por defecto del editor) TODO: eliminar con validación completa del
                        // editor
                {"slot", {"sprites/inventario/slot.png"}},
                {"slot_selected", {"sprites/inventario/slot_selected.png"}},
                {"icon_hoe", {"sprites/items/shovel_sheet.png", 16, 16, 5, 0}},
                {"icon_pickaxe", {"sprites/items/pickaxe_sheet.png", 16, 16, 5, 0}},
                {"icon_watering_can", {"sprites/items/watering_can_sheet.png", 16, 16, 5, 0}},
                {"icon_sword", {"sprites/items/sword_tool_sheet.png", 16, 16, 5, 0}},
                {"emote_water", {"sprites/emotes/emote_water.png"}},
                {"emote_npc", {"sprites/emotes/emote_npc.png"}},
                {"emote_exclamation", {"sprites/emotes/emote_exclamation.png"}},
                {"emote_gift", {"sprites/emotes/emote_gift.png"}},
                {"portal_indicator", {"sprites/tiles/portal_indicator.png", 16, 16, 0, 0}},
                {"trap_spikes", {"sprites/tiles/spikes_tileset.png", 16, 16, 0, 0}},
                {"trap_flame", {"sprites/tiles/flamethrower_tileset.png", 32, 16, 0, 0}},
                {"product_egg", {"sprites/animals/egg.png"}},
                {"product_milk", {"sprites/animals/milk.png"}},
                {"item_chest", {"sprites/robin_items/chest.png"}},
                {"item_bed", {"sprites/tiles/bed.png"}},
                {"soil_hoed", {"sprites/tiles/hoed.png", 16, 16, 0, 0}},
                {"soil_watered", {"sprites/tiles/watered.png", 16, 16, 0, 0}},
                {"hud_health_bar", {"sprites/hud/health_bar.png"}},
                {"hud_energy_bar", {"sprites/hud/energy_bar.png"}},
                {"hud_coin", {"sprites/hud/coin.png"}},
                {"hud_clock_body", {"sprites/hud/clock_body.png"}},
                {"hud_clock_hand", {"sprites/hud/clock_hand.png"}},
                {"hud_money_box", {"sprites/hud/money_box.png"}},
                {"hud_weather_sun", {"sprites/hud/clock_weather_sun.png"}},
                {"hud_weather_spring", {"sprites/hud/clock_weather_spring.png"}},
                {"skull_1", {"sprites/enemies/Skull/Idle/skull_v2_1.png"}},
                {"skull_2", {"sprites/enemies/Skull/Idle/skull_v2_2.png"}},
                {"skull_3", {"sprites/enemies/Skull/Idle/skull_v2_3.png"}},
                {"skull_4", {"sprites/enemies/Skull/Idle/skull_v2_4.png"}},
                {"flame_blue", {"sprites/enemies/Skull/fire/fire_skull.png"}},
        },
        sheets{
                {"player_body",
                 {"characters/StardewValley_Character_Farmer Base.png",
                  {16, 32, 16, 32, {0, 1, 2}}}},
                {"player_pants",
                 {"characters/StardewValley_Character_Pants.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"player_shirt",
                 {"characters/StardewValley_Character_Shirts.png", {8, 8, 8, 8, {0, 1, 3}}}},
                {"player_hair",
                 {"characters/StardewValley_Character_Hairstyles.png",
                  {16, 32, 16, 32, {0, 1, 2}}}},
                {"player_hat",
                 {"characters/StardewValley_Character_Hats.png", {20, 20, 20, 20, {0, 1, 3}}}},
                {"player_action_tool",
                 {"characters/actions/farmer_tool.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"player_action_water",
                 {"characters/actions/farmer_water.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"player_action_sword",
                 {"characters/actions/farmer_sword.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"pants_action_tool",
                 {"characters/actions/pants_tool.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"pants_action_water",
                 {"characters/actions/pants_water.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"pants_action_sword",
                 {"characters/actions/pants_sword.png", {16, 32, 16, 32, {0, 1, 2}}}},
                {"tool_hoe", {"sprites/items/shovel_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
                {"tool_pickaxe", {"sprites/items/pickaxe_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
                {"tool_watering_can",
                 {"sprites/items/watering_can_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
                {"tool_sword", {"sprites/items/sword_tool_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
                {"player_ghost", {"characters/ghost_appear.png", {16, 24, 16, 24, {0, 0, 0}}}},
                {"animal_cow", {"sprites/animals/cow.png", {32, 32, 32, 32, {1, 0, 2}}}},
                {"animal_hen", {"sprites/animals/hen.png", {16, 16, 16, 16, {0, 0, 0}}}},
        },
        crops{
                {CropType::STRAWBERRY, {"sprites/crops/crop_strawberry.png", 6}},
                {CropType::GREEN_ONION, {"sprites/crops/crop_green_onion.png", 5}},
                {CropType::POTATO, {"sprites/crops/crop_potato.png", 6}},
                {CropType::PUMPKIN, {"sprites/crops/crop_pumpkin.png", 6}},
        },
        animal_sheets{
                {AnimalType::COW, "animal_cow"},
                {AnimalType::HEN, "animal_hen"},
        },
        enemies{
                {EnemyType::SKELETON,
                 {{EnemyAction::IDLE,
                   {"sprites/enemies/Skeleton/enemies-skeleton1_idle.png", 32, 32, 6}},
                  {EnemyAction::MOVE,
                   {"sprites/enemies/Skeleton/enemies-skeleton1_movement.png", 32, 32, 10}},
                  {EnemyAction::ATTACK,
                   {"sprites/enemies/Skeleton/enemies-skeleton1_attack.png", 32, 32, 9}},
                  {EnemyAction::HURT,
                   {"sprites/enemies/Skeleton/enemies-skeleton1_take_damage.png", 32, 32, 5}},
                  {EnemyAction::DEATH,
                   {"sprites/enemies/Skeleton/enemies-skeleton1_death.png", 32, 32, 17}}}},
                {EnemyType::ORC,
                 {{EnemyAction::IDLE, {"sprites/enemies/Orcs/Orc_Idle.png", 100, 100, 6}},
                  {EnemyAction::MOVE, {"sprites/enemies/Orcs/Orc_Walk.png", 100, 100, 8}},
                  {EnemyAction::ATTACK, {"sprites/enemies/Orcs/Orc_Attack01.png", 100, 100, 6}},
                  {EnemyAction::HURT, {"sprites/enemies/Orcs/Orc_Hurt.png", 100, 100, 4}},
                  {EnemyAction::DEATH, {"sprites/enemies/Orcs/Orc_Death.png", 100, 100, 4}}}},
                {EnemyType::MALE_VAMPIRE, VAMPIRE_ACTIONS},
                {EnemyType::FEMALE_VAMPIRE, VAMPIRE_ACTIONS},
                // MALE_VAMPIRE y FEMALE_VAMPIRE comparten rutas
        } {
    const std::array<std::string, 5> qualities = {"base", "good", "excellent", "incredible",
                                                  "perfect"};
    for (const std::string name: {"strawberry", "green_onion", "potato", "pumpkin"}) {
        defs[name + "_seed"] = {"sprites/items/seeds/" + name + "_seed.png"};
        for (const std::string& quality: qualities) {
            defs[name + "_" + quality] = {"sprites/items/products/" + name + "_" + quality +
                                          ".png"};
        }
    }

    for (const std::string name: {"coal", "lapis", "silver", "gold"}) {
        defs["mineral_" + name] = {"sprites/items/minerals/" + name + ".png"};
        defs["ore_" + name] = {"sprites/items/minerals/ore_" + name + ".png"};
    }

    for (const std::string name: {"table", "chair", "lamp", "rug", "plant", "painting", "vase",
                                  "box", "sign", "bench", "deco", "shrub", "statue"}) {
        defs["furniture_" + name] = {"sprites/robin_items/" + name + ".png"};
    }
}

const SpriteDef& SpriteCatalog::find(const std::string& id) const {
    const auto it = defs.find(id);
    if (it == defs.end()) {
        throw std::runtime_error("Sprite desconocido en el catalogo: " + id);
    }
    return it->second;
}

Drawable SpriteCatalog::make_drawable(const Layer& layer, float feet_x, float feet_y,
                                      const Camera& camera) const {
    const int w = layer.src.w * SPRITE_SCALE;
    const int h = layer.src.h * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(feet_x, feet_y);

    Drawable d;
    d.sort_y = feet_y;
    d.dst = SDL2pp::Rect(feet.x - w / 2, feet.y - h, w, h);
    d.layers.push_back(layer);
    return d;
}

Drawable SpriteCatalog::make_static(const std::string& id, float feet_x, float feet_y,
                                    const Camera& camera) const {
    return make_drawable(frame(id), feet_x, feet_y, camera);
}

Drawable SpriteCatalog::make_frame(const std::string& id, int column, float feet_x, float feet_y,
                                   const Camera& camera) const {
    Layer layer = frame(id);
    layer.src.x += column * layer.src.w;
    return make_drawable(layer, feet_x, feet_y, camera);
}

Layer SpriteCatalog::frame(const std::string& id) const {
    if (defs.find(id) == defs.end()) {  // tile de un mapa: el id es la ruta del PNG en assets/world
        SDL2pp::Texture& texture = textures.load("world/" + id);
        return {&texture, SDL2pp::Rect(0, 0, texture.GetWidth(), texture.GetHeight())};
    }

    const SpriteDef& def = find(id);
    SDL2pp::Texture& texture = textures.load(def.path);
    const int fw = def.frame_w > 0 ? def.frame_w : texture.GetWidth();
    const int fh = def.frame_h > 0 ? def.frame_h : texture.GetHeight();
    return {&texture, SDL2pp::Rect(def.col * fw, def.row * fh, fw, fh)};
}

Sheet SpriteCatalog::sheet(const std::string& id) const {
    const auto it = sheets.find(id);
    if (it == sheets.end()) {
        throw std::runtime_error("Hoja desconocida en el catalogo: " + id);
    }
    return Sheet(textures.load(it->second.path), it->second.layout);
}

Layer SpriteCatalog::crop_frame(CropType type, uint8_t growth_percent) const {
    const auto it = crops.find(type);
    if (it == crops.end()) {
        throw std::runtime_error("Cultivo desconocido en el catalogo");
    }
    const CropDef& def = it->second;
    SDL2pp::Texture& texture = textures.load(def.path);
    const int phase = growth_percent * (def.frames - 1) / 100;
    constexpr int CROP_W = 16;
    constexpr int CROP_H = 32;
    return {&texture, SDL2pp::Rect(phase * CROP_W, 0, CROP_W, CROP_H)};
}

Drawable SpriteCatalog::make_crop(CropType type, uint8_t growth_percent, float feet_x, float feet_y,
                                  const Camera& camera) const {
    return make_drawable(crop_frame(type, growth_percent), feet_x, feet_y, camera);
}

Sheet SpriteCatalog::animal_sheet(AnimalType type) const {
    const auto it = animal_sheets.find(type);
    if (it == animal_sheets.end()) {
        throw std::runtime_error("Animal desconocido en el catalogo");
    }
    return sheet(it->second);
}

const EnemyActionDef& SpriteCatalog::enemy_def(EnemyType type, EnemyAction action) const {
    const auto by_type = enemies.find(type);
    if (by_type == enemies.end()) {
        throw std::runtime_error("Enemigo desconocido en el catalogo");
    }
    const auto it = by_type->second.find(action);
    if (it == by_type->second.end()) {
        throw std::runtime_error("Accion de enemigo desconocida en el catalogo");
    }
    return it->second;
}

Sheet SpriteCatalog::enemy_sheet(EnemyType type, EnemyAction action) const {
    const EnemyActionDef& def = enemy_def(type, action);
    return Sheet(textures.load(def.path),
                 {def.frame_w, def.frame_h, def.frame_w, def.frame_h, {0, 0, 0}});
}
