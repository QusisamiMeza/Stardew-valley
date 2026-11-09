#ifndef CROP_RENDERER_H
#define CROP_RENDERER_H

#include <vector>

#include "messages/tile_crop_snapshot.h"

#include "camera.h"
#include "drawable.h"
#include "sprite_catalog.h"

class CropRenderer {
public:
    explicit CropRenderer(const SpriteCatalog& sprites);

    // Las plantas van a `world` (se ordenan por Y con el resto) y los emotes de
    // "necesita agua" a `overlays` (se dibujan encima de todo).
    void collect(const std::vector<TileCropSnapshot>& tiles, const Camera& camera,
                 std::vector<Drawable>& world, std::vector<Drawable>& overlays) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // CROP_RENDERER_H
