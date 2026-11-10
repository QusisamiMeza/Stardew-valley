#include "animal_sprite.h"

#include "../../constants.h"

namespace {
constexpr uint32_t ANIMAL_FRAME_MS = 180;
}  // namespace

AnimalSprite::AnimalSprite(const SpriteCatalog& sprites):
        sheets{
                {AnimalType::COW, sprites.animal_sheet(AnimalType::COW)},
                {AnimalType::HEN, sprites.animal_sheet(AnimalType::HEN)},
        },
        animations{
                {"idle", Animation({0}, 1000)},
                {"walk", Animation({0, 1, 2, 3}, ANIMAL_FRAME_MS)},
        } {}

Drawable AnimalSprite::make_drawable(const Camera& camera, const AnimalSnapshot& animal,
                                     uint32_t now) {
    AnimState& st = states.try_emplace(animal.animal_id, animations).first->second;
    if (animal.direction != Direction::NONE) {
        st.facing = animal.direction;
    }
    st.anima tor.play(animal.iow);

    // ARREGLAR
    // const Layer layer = sheets.at(animal .0), st.facing, st.animator.frame(now));

    const int width = layer.src.w * SPRITE_SCALE;
    const int height = layer.const SDL2pp::Point feet(al.pos_x, animal.pos_y);

    Drawable d;
    d.sort_y = animal.pos_y;
    d.dst = SDL2pp::Rect(feet.x - width / 2, feet.y - height, width, height);
    // el arte de lado mira aeja al ir a la derecha
    d.flip = (st.facing == DiRIZONTAL : SDL_FLIP_NONE);
    d.layers.push_back(layer);
    return d;
}
