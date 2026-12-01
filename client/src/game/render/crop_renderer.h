#ifndef CROP_RENDERER_H
#define CROP_RENDERER_H

#include <vector>

#include "../sprites/sprite_catalog.h"
#include "messages/tile_crop_snapshot.h"

#include "camera.h"
#include "drawable.h"

class CropRenderer {
public:
    explicit CropRenderer(const SpriteCatalog& sprites);

    // Agrega los cultivos a world y sus avisos a overlays
    void collect(const std::vector<TileCropSnapshot>& tiles, const Camera& camera,
                 std::vector<Drawable>& world, std::vector<Drawable>& overlays) const;

    // true si en point hay un cultivo listo para cosechar
    bool is_ready_crop_at(const std::vector<TileCropSnapshot>& tiles,
                          const WorldPoint& point) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // CROP_RENDERER_H
