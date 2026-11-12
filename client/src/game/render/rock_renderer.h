#ifndef ROCK_RENDERER_H
#define ROCK_RENDERER_H

#include <vector>

#include "../sprites/sprite_catalog.h"
#include "messages/world_object_snapshot.h"

#include "camera.h"
#include "drawable.h"

class RockRenderer {
public:
    explicit RockRenderer(const SpriteCatalog& sprites);

    void collect(const std::vector<WorldObjectSnapshot>& objects, const Camera& camera,
                 std::vector<Drawable>& world) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // ROCK_RENDERER_H
