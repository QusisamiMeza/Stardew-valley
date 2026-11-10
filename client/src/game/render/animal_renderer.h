#ifndef ANIMAL_RENDERER_H
#define ANIMAL_RENDERER_H

#include <cstdint>
#include <vector>

#include "../sprites/animal_sprite.h"
#include "../sprites/sprite_catalog.h"

#include "animal_snapshot.h"
#include "camera.h"
#include "drawable.h"

class AnimalRenderer {
public:
    explicit AnimalRenderer(const SpriteCatalog& sprites);

    void collect(const std::vector<AnimalSnapshot>& animals, const Camera& camera,
                 std::vector<Drawable>& world) const;

    bool is_animal_at(const std::vector<AnimalSnapshot>& animals, const WorldPoint& point) const;

private:
    const SpriteCatalog& sprites;
    AnimalSprite animal_sprite;
};

#endif
