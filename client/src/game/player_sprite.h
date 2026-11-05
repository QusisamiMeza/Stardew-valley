#ifndef PLAYER_SPRITE_H
#define PLAYER_SPRITE_H

#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "messages/player_snapshot.h"

#include "camera.h"
#include "drawable.h"
#include "texture_manager.h"

class PlayerSprite {
private:
    struct AnimState {
        float last_x = 0.0f;
        float last_y = 0.0f;
        bool initialized = false;
        Direction facing = Direction::DOWN;
        uint32_t last_move_tick = 0;  // ultima vez que la posicion cambio
        uint32_t last_step_tick = 0;  // ultimo avance de frame
        int step = 0;
    };

    SDL2pp::Texture& base;  // cuerpo y brazos
    SDL2pp::Texture& pants;
    SDL2pp::Texture& shirts;
    SDL2pp::Texture& hairs;
    SDL2pp::Texture& hats;
    std::unordered_map<uint32_t, AnimState> states;  // por player_id

    void update_state(AnimState& st, const PlayerSnapshot& player);

public:
    explicit PlayerSprite(TextureManager& textures);
    Drawable make_drawable(const Camera& camera, const PlayerSnapshot& player);
};

#endif
