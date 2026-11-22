#include "crop_renderer.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr uint8_t READY_PERCENT =
        100;  // el server manda 100 cuando ya se puede cosechar - agregar en un common/
constexpr float EMOTE_HEIGHT = 1.5f;

bool is_ready(const TileCropSnapshot& tile) {
    return tile.crop_type != CropType::NONE && tile.growth_percent >= READY_PERCENT;
}
}  // namespace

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

        world.push_back(
                sprites.make_crop(tile.crop_type, tile.growth_percent, feet_x, feet_y, camera));

        if (is_ready(tile)) {
            overlays.push_back(sprites.make_static("emote_exclamation", feet_x,
                                                   feet_y - EMOTE_HEIGHT, camera));
        } else if (tile.needs_water) {
            overlays.push_back(
                    sprites.make_static("emote_water", feet_x, feet_y - EMOTE_HEIGHT, camera));
        }
    }
}

bool CropRenderer::is_ready_crop_at(const std::vector<TileCropSnapshot>& tiles,
                                    const WorldPoint& point) const {
    const int tile_x = static_cast<int>(std::floor(point.x));
    const int tile_y = static_cast<int>(std::floor(point.y));
    return std::any_of(tiles.begin(), tiles.end(), [tile_x, tile_y](const TileCropSnapshot& t) {
        return is_ready(t) && t.tile_x == tile_x && t.tile_y == tile_y;
    });
}
