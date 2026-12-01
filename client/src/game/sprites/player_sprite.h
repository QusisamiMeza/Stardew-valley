#ifndef PLAYER_SPRITE_H
#define PLAYER_SPRITE_H

#include <optional>
#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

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
    struct Pose {
        Direction dir;
        Direction side;  // LEFT usa las filas de RIGHT, espejadas
        int col;         // frame de la animacion actual
        int bob;         // rebote al caminar
        bool acting;     // hay una accion (herramienta, regar, espada) en curso
        std::string action;
        SDL2pp::Point head;  // desplazamiento de cabeza, remera y pelo
    };

    struct HeldTool {
        Layer layer;
        bool behind;  // se dibuja detras del cuerpo
    };

    Pose pose_of(const AnimState& st, uint32_t now) const;
    std::optional<HeldTool> held_tool(ItemType item, const Pose& pose) const;
    void add_body(Drawable& d, const PlayerAppearance& a, const Pose& pose) const;
    void add_held_item(Drawable& d, ItemType item, const Pose& pose) const;
    void add_head(Drawable& d, const PlayerAppearance& a, const Pose& pose) const;
    static float held_item_scale(const SDL2pp::Rect& sprite);

public:
    explicit PlayerSprite(const SpriteCatalog& sprites);

    PlayerSprite(const PlayerSprite&) = delete;
    PlayerSprite& operator=(const PlayerSprite&) = delete;

    // Sprite del jugador con su ropa, animacion y lo que tiene en la mano
    Drawable make_drawable(const Camera& camera, const PlayerSnapshot& player, uint32_t now);
};

#endif
