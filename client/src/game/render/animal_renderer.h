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

    // Los animales van a `world` (Y-sorted con el resto) y el ícono de producto listo
    // a `overlays` (se dibuja encima de todo).
    void collect(const std::vector<AnimalSnapshot>& animals, const Camera& camera, uint32_t now,
                 std::vector<Drawable>& world, std::vector<Drawable>& overlays);

private:
    const SpriteCatalog& sprites;
    AnimalSprite animal_sprite;
};

#endif
