#include "player_sprite.h"

#include <cmath>

#include "../constants.h"

namespace {
// columna dentro de la fila de la direccion para cada paso de caminata
constexpr int WALK_CYCLE[] = {0, 1, 0, 2};
constexpr int WALK_STEPS = sizeof(WALK_CYCLE) / sizeof(WALK_CYCLE[0]);
constexpr float MOVE_EPSILON = 0.001f;
// cuanto tiempo se sigue "caminando" despues del ultimo cambio de posicion;
// tiene que ser mayor que el intervalo entre snapshots del server
constexpr uint32_t MOVE_GRACE_MS = 150;

// fila de la hoja segun direccion (LEFT usa la de RIGHT y se espeja)
int row_for(Direction d) {
    switch (d) {
        case Direction::RIGHT:
        case Direction::LEFT:
            return 1;
        case Direction::UP:
            return 2;
        default:
            return 0;  // DOWN
    }
}
}  // namespace

PlayerSprite::PlayerSprite(SDL2pp::Renderer& renderer):
        body(renderer, ASSETS_PATH PATH_PLAYER_BASE) {}


void PlayerSprite::update_state(AnimState& st, const PlayerSnapshot& player) {
    const uint32_t now = SDL_GetTicks();

    if (player.direction != Direction::NONE) {
        st.facing = player.direction;
    }

    if (!st.initialized) {
        st.last_x = player.pos_x;
        st.last_y = player.pos_y;
        st.last_step_tick = now;
        st.initialized = true;
        return;
    }

    const bool changed = std::fabs(player.pos_x - st.last_x) > MOVE_EPSILON ||
                         std::fabs(player.pos_y - st.last_y) > MOVE_EPSILON;
    if (changed) {
        st.last_move_tick = now;
        st.last_x = player.pos_x;
        st.last_y = player.pos_y;
    }

    const bool moving = st.last_move_tick != 0 && (now - st.last_move_tick) < MOVE_GRACE_MS;

    if (moving) {
        if (now - st.last_step_tick >= WALK_FRAME_MS) {
            st.step = (st.step + 1) % WALK_STEPS;
            st.last_step_tick = now;
        }
    } else {
        st.step = 0;  // frame idle
        st.last_step_tick = now;
    }
}

SDL2pp::Rect PlayerSprite::source_rect(const AnimState& st) const {
    const int col = WALK_CYCLE[st.step];
    return SDL2pp::Rect(col * FRAME_WIDTH, row_for(st.facing) * FRAME_HEIGHT, FRAME_WIDTH,
                        FRAME_HEIGHT);
}


void PlayerSprite::draw(SDL2pp::Renderer& renderer, const Camera& camera,
                        const PlayerSnapshot& player) {
    AnimState& st = states[player.player_id];
    update_state(st, player);

    const int width = FRAME_WIDTH * SPRITE_SCALE;
    const int height = FRAME_HEIGHT * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(player.pos_x, player.pos_y);
    const int x = feet.x - width / 2;
    const int y = feet.y - height;

    const SDL_RendererFlip flip =
            (st.facing == Direction::LEFT) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    renderer.Copy(body, source_rect(st), SDL2pp::Rect(x, y, width, height), 0.0, SDL2pp::NullOpt,
                  flip);
}
