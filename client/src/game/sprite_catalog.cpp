#include "sprite_catalog.h"

#include <stdexcept>

#include "../constants.h"

SpriteCatalog::SpriteCatalog(TextureManager& textures):
        textures(textures),
        defs{
                {"tree", {"sprites/tiles/tree.png"}},
                {"rock", {"sprites/tiles/rock.png"}},
                {"fence", {"sprites/tiles/fence.png", 16, 16, 0, 0}},
                {"grass", {"sprites/tiles/grass.png", 16, 16, 0, 0}},
                {"dirt", {"sprites/tiles/dirt.png", 16, 16, 1, 2}},
                {"path", {"sprites/tiles/path.png", 16, 16, 1, 1}},
                {"water", {"sprites/tiles/water.png", 16, 16, 1, 0}},
                {"sand", {"sprites/tiles/sand.png", 16, 16, 0, 0}},  // agregar mas sprites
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
    const SpriteDef& def = find(id);
    SDL2pp::Texture& texture = textures.load(def.path);
    const int fw = def.frame_w > 0 ? def.frame_w : texture.GetWidth();
    const int fh = def.frame_h > 0 ? def.frame_h : texture.GetHeight();
    return {&texture, SDL2pp::Rect(def.col * fw, def.row * fh, fw, fh)};
}
