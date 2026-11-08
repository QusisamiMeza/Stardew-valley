#include "sprite_catalog.h"

#include <stdexcept>

#include "../constants.h"

SpriteCatalog::SpriteCatalog(TextureManager& textures):
        textures(textures),
        defs{
                {"ground",
                 {"sprites/tiles/empty.png", 16, 16, 0,
                  0}},  // (suelo por defecto del editor) TODO: eliminar con validación completa del
                        // editor
                {"slot", {"sprites/menu_elements.png", 16, 16, 0, 5}},
                {"slot_selected", {"sprites/menu_elements.png", 16, 16, 0, 4}},
                {"icon_hoe", {"sprites/items/shovel_sheet.png", 16, 16, 5, 0}},
                {"icon_pickaxe", {"sprites/items/pickaxe_sheet.png", 16, 16, 5, 0}},
                {"icon_watering_can",
                 {"sprites/items/watering_can_sheet.png", 16, 16, 5, 0}},  // agregar mas sprites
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
                // el sombrero tiene 4 filas: abajo, derecha, izquierda, arriba
                {"player_hat",
                 {"characters/StardewValley_Character_Hats.png", {20, 20, 20, 20, {0, 1, 3}}}},
                {"tool_hoe", {"sprites/items/shovel_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
                {"tool_pickaxe", {"sprites/items/pickaxe_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
                {"tool_watering_can",
                 {"sprites/items/watering_can_sheet.png", {16, 32, 16, 32, {0, 0, 0}}}},
        } {}

const SpriteDef& SpriteCatalog::find(const std::string& id) const {
    const auto it = defs.find(id);
    if (it == defs.end()) {
        throw std::runtime_error("Sprite desconocido en el catalogo: " + id);
    }
    return it->second;
}

Drawable SpriteCatalog::make_static(const std::string& id, float feet_x, float feet_y,
                                    const Camera& camera) const {
    const Layer layer = frame(id);
    const int w = layer.src.w * SPRITE_SCALE;
    const int h = layer.src.h * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(feet_x, feet_y);

    Drawable d;
    d.sort_y = feet_y;
    d.dst = SDL2pp::Rect(feet.x - w / 2, feet.y - h, w, h);
    d.layers.push_back(layer);
    return d;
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
