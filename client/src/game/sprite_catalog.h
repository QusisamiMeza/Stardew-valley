#ifndef SPRITE_CATALOG_H
#define SPRITE_CATALOG_H

#include <string>
#include <unordered_map>

#include "camera.h"
#include "drawable.h"
#include "sheet.h"
#include "texture_manager.h"

struct SpriteDef {
    std::string path;
    int frame_w = 0;
    int frame_h = 0;
    int col = 0;
    int row = 0;
};

struct SheetDef {
    std::string path;
    Sheet::Layout layout;
};

class SpriteCatalog {
public:
    explicit SpriteCatalog(TextureManager& textures);

    Drawable make_static(const std::string& id, float feet_x, float feet_y,
                         const Camera& camera) const;
    Layer frame(const std::string& id) const;
    Sheet sheet(const std::string& id) const;

private:
    TextureManager& textures;
    std::unordered_map<std::string, SpriteDef> defs;
    std::unordered_map<std::string, SheetDef> sheets;

    const SpriteDef& find(const std::string& id) const;
};

#endif
