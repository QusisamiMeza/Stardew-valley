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

int hat_row_for(Direction d) {
    switch (d) {
        case Direction::RIGHT:
        case Direction::LEFT:
            return 1;  // LEFT usa la de RIGHT y se espeja, como el resto
        case Direction::UP:
            return 3;
        default:
            return 0;  // DOWN
    }
}

// Variante de cuerpo elegida en Qt: fila de abajo de la hoja (y=672).
constexpr int BODY_Y = 672;
constexpr int ARMS_X = 96;  // los brazos son otra capa, misma grilla corrida 96 px

// Offsets de cada capa respecto al cuerpo (los mismos de CharacterScreen)
const SDL2pp::Point SHIRT_OFFSET(4, 16);
const SDL2pp::Point HAIR_OFFSET(0, 1);
const SDL2pp::Point HAT_OFFSET(-2, -4);
}  // namespace

PlayerSprite::PlayerSprite(TextureManager& textures):
        base(textures.load("characters/StardewValley_Character_Farmer Base.png")),
        pants(textures.load("characters/StardewValley_Character_Pants.png")),
        shirts(textures.load("characters/StardewValley_Character_Shirts.png")),
        hairs(textures.load("characters/StardewValley_Character_Hairstyles.png")),
        hats(textures.load("characters/StardewValley_Character_Hats.png")) {}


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
        st.step = 0;
        st.last_step_tick = now;
    }
}

Drawable PlayerSprite::make_drawable(const Camera& camera, const PlayerSnapshot& player) {
    AnimState& st = states[player.player_id];
    update_state(st, player);

    const int width = FRAME_WIDTH * SPRITE_SCALE;
    const int height = FRAME_HEIGHT * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(player.pos_x, player.pos_y);

    Drawable d;
    d.sort_y = player.pos_y;
    d.dst = SDL2pp::Rect(feet.x - width / 2, feet.y - height, width, height);
    d.flip = (st.facing == Direction::LEFT) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    const PlayerAppearance& a = player.appearance;
    const int col = WALK_CYCLE[st.step];
    const int row = row_for(st.facing);  // 0 abajo, 1 lado, 2 arriba

    // de abajo hacia arriba: cuerpo, pantalon, camisa, brazos, pelo, sombrero
    d.layers.push_back({&base, SDL2pp::Rect(col * 16, BODY_Y + row * 32, 16, 32)});
    d.layers.push_back({&pants, SDL2pp::Rect((a.pants % 10) * 192 + col * 16,
                                             (a.pants / 10) * 688 + row * 32, 16, 32)});
    d.layers.push_back({&shirts,
                        SDL2pp::Rect((a.shirt % 16) * 8, (a.shirt / 16) * 32 + row * 8, 8, 8),
                        SHIRT_OFFSET});
    d.layers.push_back({&base, SDL2pp::Rect(ARMS_X + col * 16, BODY_Y + row * 32, 16, 32)});
    d.layers.push_back({&hairs,
                        SDL2pp::Rect((a.hair % 16) * 16, (a.hair / 16) * 96 + row * 32, 16, 32),
                        HAIR_OFFSET});
    if (a.hat > 0) {  // 0 = sin sombrero; el indice real es hat - 1
        const int hat = a.hat - 1;
        d.layers.push_back({&hats,
                            SDL2pp::Rect((hat % 12) * 20,
                                         (hat / 12) * 80 + hat_row_for(st.facing) * 20, 20, 20),
                            HAT_OFFSET});
    }
    return d;
}
