#ifndef ANIMAL_SPRITE_H
#define ANIMAL_SPRITE_H

#include <unordered_map>

#include "../render/camera.h"
#include "../render/drawable.h"
#include "messages/animal_snapshot.h"

#include "sheet.h"
#include "sprite_catalog.h"

class AnimalSprite {
private:
    std::unordered_map<AnimalType, Sheet> sheets;

public:
    explicit AnimalSprite(const SpriteCatalog& sprites);

    // Sprite del animal en su posicion
    Drawable make_drawable(const Camera& camera, const AnimalSnapshot& animal) const;
};

#endif
