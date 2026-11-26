#ifndef PLAYER_SPRITE_H
#define PLAYER_SPRITE_H

#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "../death/fainted_players.h"
#include "../render/camera.h"
#include "../render/drawable.h"
#include "messages/inventory.h"
#include "messages/player_snapshot.h"

#include "animator.h"
#include "sheet.h"
#include "sprite_catalog.h"
#include "texture_manager.h"

class PlayerSprite {
private:
    struct AnimState {
        explicit AnimState(const AnimationSet& set): animator(set) {}

        float last_x = 0.0f;
        float last_y = 0.0f;
        bool initialized = false;
        Direction facing = Direction::DOWN;
        uint32_t last_move_tick = 0;  // ultima vez que la posicion cambio
        uint8_t last_action = 0;
        std::string action;
        Animator animator;
    };

    const FaintedPlayers& fainted_players;
    Sheet body;  // cuerpo y brazos
    Sheet pants;
    Sheet shirts;
    Sheet hairs;
    Sheet hats;
    Sheet ghost;
    std::unordered_map<std::string, Sheet> action_bodies;
    std::unordered_map<std::string, Sheet> action_pants;
    std::unordered_map<ItemType, Sheet> tools;
    std::unordered_map<ItemType, Layer> held_items;
    AnimationSet animations;
    std::unordered_map<uint32_t, AnimState> states;  // por player_id

    void update_state(AnimState& st, const PlayerSnapshot& player, uint32_t now);
    bool update_action(AnimState& st, const PlayerSnapshot& player, uint32_t now);
    float held_item_scale(const SDL2pp::Rect& sprite);

public:
    PlayerSprite(const SpriteCatalog& sprites, const FaintedPlayers& fainted_players);

    PlayerSprite(const PlayerSprite&) = delete;
    PlayerSprite& operator=(const PlayerSprite&) = delete;

    Drawable make_drawable(const Camera& camera, const PlayerSnapshot& player, uint32_t now);
};

#endif
