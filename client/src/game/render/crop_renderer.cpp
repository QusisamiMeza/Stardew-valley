#include "crop_renderer.h"

CropRenderer::CropRenderer(const SpriteCatalog& sprites): sprites(sprites) {}

void CropRenderer::collect(const std::vector<TileCropSnapshot>& tiles, const Camera& camera,
                           std::vector<Drawable>& world, std::vector<Drawable>& overlays) const {
    for (const TileCropSnapshot& tile: tiles) {
        const float feet_x = tile.tile_x + 0.5f;
        const float feet_y = static_cast<float>(tile.tile_y + 1);

        // renderizado de la tierra arada y regada
        // TODO: no es correcto que vaya acá, puede ser necesario un FarmRenderer o algo similar
        // (matias)
        Drawable soil = sprites.make_static("soil_hoed", feet_x, feet_y, camera);
        soil.on_ground = true;
        world.push_back(soil);

        if (tile.is_watered) {
            Drawable watered_soil = sprites.make_static("soil_watered", feet_x, feet_y, camera);
            watered_soil.on_ground = true;
            world.push_back(watered_soil);
        }

        if (tile.crop_type == CropType::NONE) {
            continue;
        }

        /* Orden anterior: ahora linea 8 y 9
        const float feet_x = tile.tile_x + 0.5f;
        const float feet_y = static_cast<float>(tile.tile_y + 1);
        */
        world.push_back(
                sprites.make_crop(tile.crop_type, tile.growth_percent, feet_x, feet_y, camera));

        if (tile.needs_water) {
            overlays.push_back(sprites.make_static("emote_water", feet_x, feet_y - 1.0f, camera));
        }
    }
}
