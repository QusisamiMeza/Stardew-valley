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

    void collect(const std::vector<TileCropSnapshot>& tiles, const Camera& camera,
                 std::vector<Drawable>& world, std::vector<Drawable>& overlays) const;

    bool is_ready_crop_at(const std::vector<TileCropSnapshot>& tiles,
                          const WorldPoint& point) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // CROP_RENDERER_H
