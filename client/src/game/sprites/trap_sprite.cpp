#include "trap_sprite.h"

#include <unordered_map>

#include "../../constants.h"

#include "animation.h"

const uint32_t TRAP_FRAME_MS = SERVER_TICK_MS;

const Animation SPIKES_RISE({1, 2, 3}, TRAP_FRAME_MS, false);
const Animation SPIKES_FALL({3, 2, 1, 0}, TRAP_FRAME_MS, false);

const Animation FLAME_IGNITE({0, 0, 1}, TRAP_FRAME_MS, false);
const uint32_t FLAME_FADE_MS = 3 * TRAP_FRAME_MS;
const int FLAME_FADE_FRAME = 2;

// El sprite de la llama apunta a la derecha y cubre dos celdas: la pared y la de daño.
// draw() rota sobre los pies del sprite: feet_dx/feet_dy los ubican para que la llama
// ya rotada, quede centrada en el borde entre la pared y la celda.
struct FlamePose {
    float feet_dx;
    float feet_dy;
    double angle;
    SDL_RendererFlip flip;
};

const std::unordered_map<Direction, FlamePose> FLAME_POSES{
        {Direction::RIGHT, {0.0f, 1.0f, 0.0, SDL_FLIP_NONE}},
        {Direction::LEFT, {1.0f, 1.0f, 0.0, SDL_FLIP_HORIZONTAL}},
        {Direction::DOWN, {0.0f, 0.0f, 90.0, SDL_FLIP_NONE}},
        {Direction::UP, {1.0f, 1.0f, -90.0, SDL_FLIP_NONE}},
};


TrapSprite::TrapSprite(const SpriteCatalog& sprites): sprites(sprites) {}

Drawable TrapSprite::make_drawable(const Camera& camera, const TrapSnapshot& trap) const {
    if (trap.type == TrapType::FLAMETHROWER) {
        return make_flame(camera, trap);
    }

    return make_spikes(camera, trap);
}

Drawable TrapSprite::make_spikes(const Camera& camera, const TrapSnapshot& trap) const {
    const Animation& clip = trap.active ? SPIKES_RISE : SPIKES_FALL;

    Drawable d = sprites.make_frame("trap_spikes", clip.frame_at(time_since_phase_start_ms(trap)),
                                    trap.pos_x + 0.5f, trap.pos_y + 1.0f, camera);
    d.on_ground = true;

    return d;
}

Drawable TrapSprite::make_flame(const Camera& camera, const TrapSnapshot& trap) const {
    const FlamePose& pose = FLAME_POSES.at(trap.facing);

    Drawable d = sprites.make_frame("trap_flame", flame_frame(trap), trap.pos_x + pose.feet_dx,
                                    trap.pos_y + pose.feet_dy, camera);
    d.layers.front().angle = pose.angle;
    d.flip = pose.flip;
    d.sort_y = trap.pos_y + 1.0f;

    return d;
}

int TrapSprite::flame_frame(const TrapSnapshot& trap) {
    if (trap.phase_left_ms <= FLAME_FADE_MS) {
        return FLAME_FADE_FRAME;
    }

    return FLAME_IGNITE.frame_at(time_since_phase_start_ms(trap));
}

uint32_t TrapSprite::time_since_phase_start_ms(const TrapSnapshot& trap) {
    return trap.phase_total_ms - trap.phase_left_ms;
}
