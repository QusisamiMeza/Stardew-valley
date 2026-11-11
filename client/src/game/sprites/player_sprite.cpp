#include "player_sprite.h"

#include <cmath>

#include "../../constants.h"

namespace {

constexpr float MOVE_EPSILON = 0.001f;
// cuanto tiempo se sigue "caminando" despues del ultimo cambio de posicion;
// tiene que ser mayor que el intervalo entre snapshots del server
constexpr uint32_t MOVE_GRACE_MS = 150;

const SDL2pp::Point BODY_ORIGIN(0, 672);   // variante de cuerpo elegida en Qt
const SDL2pp::Point ARMS_ORIGIN(96, 672);  // los brazos son otra capa, misma grilla

// Offsets de cada capa respecto al cuerpo (los mismos de CharacterScreen)
const SDL2pp::Point SHIRT_OFFSET(4, 16);
const SDL2pp::Point HAIR_OFFSET(0, 1);
const SDL2pp::Point HAT_OFFSET(-2, -4);

const std::unordered_map<Direction, int> TOOL_CELL{
        {Direction::DOWN, 1},
        {Direction::RIGHT, 2},
        {Direction::LEFT, 2},
        {Direction::UP, 3},
};

const std::unordered_map<Direction, SDL2pp::Point> TOOL_OFFSET{
        {Direction::DOWN, {8, 9}},
        {Direction::RIGHT, {8, 5}},
        {Direction::LEFT, {8, 5}},
        {Direction::UP, {-3, 5}},
};

const std::unordered_map<Direction, SDL2pp::Point> SEED_OFFSET{
        {Direction::DOWN, {9, 16}},
        {Direction::RIGHT, {10, 16}},
        {Direction::LEFT, {10, 16}},
        {Direction::UP, {-2, 16}},
};

constexpr float TOOL_SCALE = 0.60f;
constexpr float SEED_SCALE = 0.50f;

}  // namespace

PlayerSprite::PlayerSprite(const SpriteCatalog& sprites):
        body(sprites.sheet("player_body")),
        pants(sprites.sheet("player_pants")),
        shirts(sprites.sheet("player_shirt")),
        hairs(sprites.sheet("player_hair")),
        hats(sprites.sheet("player_hat")),
        tools{{ItemType::HOE, sprites.sheet("tool_hoe")},
              {ItemType::PICKAXE, sprites.sheet("tool_pickaxe")},
              {ItemType::WATERING_CAN, sprites.sheet("tool_watering_can")},
              {ItemType::SWORD, sprites.sheet("tool_sword")}},
        held_seeds{
                {ItemType::STRAWBERRY_SEED, sprites.frame("strawberry_seed")},
                {ItemType::GREEN_ONION_SEED, sprites.frame("green_onion_seed")},
                {ItemType::POTATO_SEED, sprites.frame("potato_seed")},
                {ItemType::PUMPKIN_SEED, sprites.frame("pumpkin_seed")},
        },
        animations{
                {"idle", Animation({0}, 1000)},
                {"walk", Animation({0, 1, 0, 2}, WALK_FRAME_MS)},
        } {}


void PlayerSprite::update_state(AnimState& st, const PlayerSnapshot& player, uint32_t now) {
    if (player.direction != Direction::NONE) {
        st.facing = player.direction;
    }

    if (!st.initialized) {
        st.last_x = player.pos_x;
        st.last_y = player.pos_y;
        st.initialized = true;
        st.animator.play("idle", now);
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
    st.animator.play(moving ? "walk" : "idle", now);
}

Drawable PlayerSprite::make_drawable(const Camera& camera, const PlayerSnapshot& player,
                                     uint32_t now) {
    AnimState& st = states.try_emplace(player.player_id, animations).first->second;
    update_state(st, player, now);

    const int width = FRAME_WIDTH * SPRITE_SCALE;
    const int height = FRAME_HEIGHT * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(player.pos_x, player.pos_y);

    Drawable d;
    d.sort_y = player.pos_y;
    d.dst = SDL2pp::Rect(feet.x - width / 2, feet.y - height, width, height);
    d.flip = (st.facing == Direction::LEFT) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    const PlayerAppearance& a = player.appearance;
    const int col = st.animator.frame(now);
    const Direction dir = st.facing;

    const int bob = (col == 0) ? 0 : 1;

    d.layers.push_back(body.layer(BODY_ORIGIN, dir, col));
    d.layers.push_back(
            pants.layer(SDL2pp::Point((a.pants % 10) * 192, (a.pants / 10) * 688), dir, col));
    d.layers.push_back(shirts.layer(SDL2pp::Point((a.shirt % 16) * 8, (a.shirt / 16) * 32), dir, 0,
                                    SDL2pp::Point(SHIRT_OFFSET.x, SHIRT_OFFSET.y + bob)));
    d.layers.push_back(body.layer(ARMS_ORIGIN, dir, col));

    const ItemType item = static_cast<ItemType>(player.equipped_item_id);
    const SDL2pp::Point hand = TOOL_OFFSET.at(dir);

    const auto tool = tools.find(item);
    if (tool != tools.end()) {
        Layer held = tool->second.layer(SDL2pp::Point(0, 0), dir, TOOL_CELL.at(dir),
                                        SDL2pp::Point(hand.x, hand.y + bob));
        held.scale = TOOL_SCALE;
        d.layers.push_back(held);
    }

    const auto seed = held_seeds.find(item);
    if (seed != held_seeds.end()) {
        const SDL2pp::Point seed_hand = SEED_OFFSET.at(dir);
        Layer held = seed->second;
        held.offset = SDL2pp::Point(seed_hand.x, seed_hand.y + bob);
        held.scale = SEED_SCALE;
        d.layers.push_back(held);
    }

    d.layers.push_back(hairs.layer(SDL2pp::Point((a.hair % 16) * 16, (a.hair / 16) * 96), dir, 0,
                                   SDL2pp::Point(HAIR_OFFSET.x, HAIR_OFFSET.y + bob)));
    if (a.hat > 0) {
        const int hat = a.hat - 1;
        d.layers.push_back(hats.layer(SDL2pp::Point((hat % 12) * 20, (hat / 12) * 80), dir, 0,
                                      SDL2pp::Point(HAT_OFFSET.x, HAT_OFFSET.y + bob)));
    }
    return d;
}
