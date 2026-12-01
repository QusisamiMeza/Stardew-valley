#ifndef SPRITE_CATALOG_H
#define SPRITE_CATALOG_H

#include <string>
#include <unordered_map>

#include "../render/camera.h"
#include "../render/drawable.h"

#include "protocol_enums.h"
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

struct CropDef {
    std::string path;
    int frames;
};

struct EnemyActionDef {
    std::string path;
    int frame_w;
    int frame_h;
    int frames;
};

class SpriteCatalog {
public:
    explicit SpriteCatalog(TextureManager& textures);

    // Sprite fijo con id parado en (feet_x, feet_y)
    Drawable make_static(const std::string& id, float feet_x, float feet_y,
                         const Camera& camera) const;
    // Como make_static pero con la columna column de la hoja
    Drawable make_frame(const std::string& id, int column, float feet_x, float feet_y,
                        const Camera& camera) const;
    // Capa con el sprite id
    Layer frame(const std::string& id) const;
    // Hoja de animacion id
    Sheet sheet(const std::string& id) const;

    // Sprite del cultivo segun cuanto crecio
    Drawable make_crop(CropType type, uint8_t growth_percent, float feet_x, float feet_y,
                       const Camera& camera) const;
    // Capa del cultivo segun cuanto crecio
    Layer crop_frame(CropType type, uint8_t growth_percent) const;
    // Hoja de animacion del animal
    Sheet animal_sheet(AnimalType type) const;

    // Datos de la hoja del enemigo para esa accion
    const EnemyActionDef& enemy_def(EnemyType type, EnemyAction action) const;
    // Hoja de animacion del enemigo para esa accion
    Sheet enemy_sheet(EnemyType type, EnemyAction action) const;

private:
    TextureManager& textures;
    std::unordered_map<std::string, SpriteDef> defs;
    std::unordered_map<std::string, SheetDef> sheets;
    std::unordered_map<CropType, CropDef> crops;
    std::unordered_map<AnimalType, std::string> animal_sheets;
    std::unordered_map<EnemyType, std::unordered_map<EnemyAction, EnemyActionDef>> enemies;

    Drawable make_drawable(const Layer& layer, float feet_x, float feet_y,
                           const Camera& camera) const;

    const SpriteDef& find(const std::string& id) const;
};

#endif
