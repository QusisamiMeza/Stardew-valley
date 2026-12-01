#include "animal_sprite.h"

#include "../../constants.h"

AnimalSprite::AnimalSprite(const SpriteCatalog& sprites):
        sheets{
                {AnimalType::COW, sprites.animal_sheet(AnimalType::COW)},
                {AnimalType::HEN, sprites.animal_sheet(AnimalType::HEN)},
        } {}

Drawable AnimalSprite::make_drawable(const Camera& camera, const AnimalSnapshot& animal) const {
    const Layer layer = sheets.at(animal.type).layer(SDL2pp::Point(0, 0), Direction::DOWN, 0);

    const int width = layer.src.w * SPRITE_SCALE;
    const int height = layer.src.h * SPRITE_SCALE;
    const float feet_x = animal.pos_x + 0.5f;
    const float feet_y = animal.pos_y + 1.0f;
    const SDL2pp::Point feet = camera.world_to_screen(feet_x, feet_y);

    Drawable d;
    d.sort_y = feet_y;
    d.dst = SDL2pp::Rect(feet.x - width / 2, feet.y - height, width, height);
    d.layers.push_back(layer);
    return d;
}
