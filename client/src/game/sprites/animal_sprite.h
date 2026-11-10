#ifndef ANIMAL_SPRITE_H
#define ANIMAL_SPRITE_H

#include <cstdint>
#include <unordered_map>

#include "../render/camera.h"
#include "../render/drawable.h"

#include "animal_snapshot.h"  //CAUNDO ESTE EL PROTOCOLO
#include "animator.h"
#include "sheet.h"
#include "sprite_catalog.h"

class AnimalSprite {
private:
    struct AnimState {
        explicit AnimState(const AnimationSet& set): animator(set) {}

        Direction facing = Direction::DOWN;
        Animator animator;
    };

    std::unordered_map<AnimalType, Sheet> sheets;
    AnimationSet animations;
    std::unordered_map<uint32_t, AnimState> states;  // por animal_id

public:
    explicit AnimalSprite(const SpriteCatalog& sprites);

    AnimalSprite(const AnimalSprite&) = delete;
    AnimalSprite& operator=(const AnimalSprite&) = delete;

    Drawable make_drawable(const Camera& camera, const AnimalSnapshot& animal, uint32_t now);
};

#endif
