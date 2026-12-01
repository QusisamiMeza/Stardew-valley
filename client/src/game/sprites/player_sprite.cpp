#include "player_sprite.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include "../../constants.h"

namespace {

constexpr float MOVE_EPSILON = 0.001f;

// cuanto tiempo se sigue "caminando" despues del ultimo cambio de posicion
constexpr uint32_t MOVE_GRACE_MS = 150;

const SDL2pp::Point BODY_ORIGIN(0, 672);   // variante de cuerpo elegida en Qt
const SDL2pp::Point ARMS_ORIGIN(96, 672);  // los brazos son otra capa, misma grilla

// Offsets de cada capa respecto al cuerpo (los mismos de CharacterScreen)
const SDL2pp::Point SHIRT_OFFSET(4, 16);
const SDL2pp::Point HAIR_OFFSET(0, 1);
const SDL2pp::Point HAT_OFFSET(-2, -4);

constexpr uint32_t GHOST_FRAME_MS = 250;
const SDL2pp::Point GHOST_OFFSET(0, 8);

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

const std::unordered_map<Direction, SDL2pp::Point> ITEM_OFFSET{
        {Direction::DOWN, {9, 16}},
        {Direction::RIGHT, {10, 16}},
        {Direction::LEFT, {10, 16}},
        {Direction::UP, {-2, 16}},
};

// Grillas de las hojas de ropa: cuántas variantes por fila y cuánto mide cada celda
constexpr int PANTS_COLUMNS = 10;
const SDL2pp::Point PANTS_CELL(192, 688);
const SDL2pp::Point ACTION_PANTS_CELL(96, 96);
constexpr int SHIRT_COLUMNS = 16;
const SDL2pp::Point SHIRT_CELL(8, 32);
constexpr int HAIR_COLUMNS = 16;
const SDL2pp::Point HAIR_CELL(16, 96);
constexpr int HAT_COLUMNS = 12;
const SDL2pp::Point HAT_CELL(20, 80);

SDL2pp::Point grid_origin(int index, int columns, const SDL2pp::Point& cell) {
    return SDL2pp::Point((index % columns) * cell.x, (index / columns) * cell.y);
}

constexpr float TOOL_SCALE = 0.60f;
constexpr float ITEM_SCALE = 0.50f;
constexpr float ITEM_MAX_PX = 12.0f;

const SDL2pp::Point ACTION_BODY_ORIGIN(0, 0);
const SDL2pp::Point ACTION_ARMS_ORIGIN(96, 0);

const std::unordered_map<ItemType, std::string> ACTION_OF{
        {ItemType::HOE, "tool"},
        {ItemType::PICKAXE, "tool"},
        {ItemType::WATERING_CAN, "water"},
        {ItemType::SWORD, "sword"},
        {ItemType::STRAWBERRY_SEED, "water"},
        {ItemType::GREEN_ONION_SEED, "water"},
        {ItemType::POTATO_SEED, "water"},
        {ItemType::PUMPKIN_SEED, "water"},
};

using FrameOffsets = std::unordered_map<Direction, std::vector<SDL2pp::Point>>;

const std::unordered_map<std::string, FrameOffsets> HEAD_OFFSET{
        {"tool",
         {{Direction::DOWN, {{0, 1}, {0, 0}, {0, -1}, {0, -2}, {0, 0}}},
          {Direction::RIGHT, {{-1, 0}, {0, -1}, {0, -2}, {0, -3}, {0, -2}}},
          {Direction::UP, {{0, 1}, {0, 1}, {0, 0}, {0, 0}, {0, 1}}}}},
        {"water",
         {{Direction::DOWN, {{0, 4}, {0, 3}}},
          {Direction::RIGHT, {{0, 2}, {-1, 1}}},
          {Direction::UP, {{0, 4}, {0, 2}}}}},
        {"sword",
         {{Direction::DOWN, {{0, -1}, {0, -1}, {0, 1}, {0, 1}, {0, 3}, {0, 3}}},
          {Direction::RIGHT, {{0, -1}, {0, -1}, {0, 0}, {0, 1}, {0, 0}, {0, 0}}},
          {Direction::UP, {{0, 1}, {0, 1}, {0, 0}, {0, 0}, {0, 1}, {0, 1}}}}},
};

struct ToolPose {
    int cell;
    SDL2pp::Point offset;
    double angle;
    bool behind;
};

const std::unordered_map<std::string, std::unordered_map<Direction, std::vector<ToolPose>>>
        TOOL_POSE{
                {"tool",
                 {{Direction::DOWN,
                   {{0, {-1, -6}, 0, true},
                    {0, {2, -3}, 0, true},
                    {1, {3, 10}, 0, false},
                    {1, {3, 12}, 0, false},
                    {1, {3, 13}, 0, false}}},
                  {Direction::RIGHT,
                   {{2, {-2, -7}, -70, true},
                    {2, {3, -8}, -20, false},
                    {2, {8, -6}, 30, false},
                    {2, {8, -3}, 80, false},
                    {2, {8, -1}, 110, false}}},
                  {Direction::UP,
                   {{4, {3, -9}, 0, true},
                    {4, {3, -10}, 0, true},
                    {4, {3, -6}, 0, true},
                    {4, {3, -3}, 0, true},
                    {4, {3, -2}, 0, true}}}}},
                {"water",
                 {{Direction::DOWN, {{1, {3, 12}, 0, false}, {1, {3, 10}, 0, false}}},
                  {Direction::RIGHT, {{4, {7, 10}, 0, false}, {4, {7, 9}, 0, false}}},
                  {Direction::UP, {{3, {3, 6}, 0, true}, {3, {3, 6}, 0, true}}}}},
                {"sword",
                 {{Direction::DOWN,
                   {{0, {3, -8}, 0, true},
                    {0, {3, -5}, 30, true},
                    {0, {3, -3}, 80, false},
                    {0, {3, 2}, 130, false},
                    {0, {3, 4}, 160, false},
                    {0, {3, 6}, 180, false}}},
                  {Direction::RIGHT,
                   {{0, {-2, -9}, -90, true},
                    {0, {1, -8}, -45, true},
                    {0, {5, -5}, 0, false},
                    {0, {6, 0}, 45, false},
                    {0, {7, 2}, 90, false},
                    {0, {8, 3}, 120, false}}},
                  {Direction::UP,
                   {{0, {3, -9}, -90, true},
                    {0, {3, -9}, -45, true},
                    {0, {3, -9}, 0, true},
                    {0, {3, -9}, 45, true},
                    {0, {3, -9}, 90, true},
                    {0, {3, -9}, 120, true}}}}},
        };

}  // namespace

PlayerSprite::PlayerSprite(const SpriteCatalog& sprites):
        body(sprites.sheet("player_body")),
        pants(sprites.sheet("player_pants")),
        shirts(sprites.sheet("player_shirt")),
        hairs(sprites.sheet("player_hair")),
        hats(sprites.sheet("player_hat")),
        ghost(sprites.sheet("player_ghost")),
        action_bodies{{"tool", sprites.sheet("player_action_tool")},
                      {"water", sprites.sheet("player_action_water")},
                      {"sword", sprites.sheet("player_action_sword")}},
        action_pants{{"tool", sprites.sheet("pants_action_tool")},
                     {"water", sprites.sheet("pants_action_water")},
                     {"sword", sprites.sheet("pants_action_sword")}},
        tools{{ItemType::HOE, sprites.sheet("tool_hoe")},
              {ItemType::PICKAXE, sprites.sheet("tool_pickaxe")},
              {ItemType::WATERING_CAN, sprites.sheet("tool_watering_can")},
              {ItemType::SWORD, sprites.sheet("tool_sword")}},
        held_items{
                {ItemType::STRAWBERRY_SEED, sprites.frame("strawberry_seed")},
                {ItemType::GREEN_ONION_SEED, sprites.frame("green_onion_seed")},
                {ItemType::POTATO_SEED, sprites.frame("potato_seed")},
                {ItemType::PUMPKIN_SEED, sprites.frame("pumpkin_seed")},
                {ItemType::STRAWBERRY, sprites.frame("strawberry_base")},
                {ItemType::GREEN_ONION, sprites.frame("green_onion_base")},
                {ItemType::POTATO, sprites.frame("potato_base")},
                {ItemType::PUMPKIN, sprites.frame("pumpkin_base")},
                {ItemType::COAL, sprites.frame("mineral_coal")},
                {ItemType::LAPIS, sprites.frame("mineral_lapis")},
                {ItemType::SILVER, sprites.frame("mineral_silver")},
                {ItemType::GOLD, sprites.frame("mineral_gold")},
                {ItemType::MILK, sprites.frame("product_milk")},
                {ItemType::EGG, sprites.frame("product_egg")},
                {ItemType::CHEST, sprites.frame("item_chest")},
                {ItemType::BED, sprites.frame("item_bed")},
                {ItemType::FURNITURE_TABLE, sprites.frame("furniture_table")},
                {ItemType::FURNITURE_CHAIR, sprites.frame("furniture_chair")},
                {ItemType::FURNITURE_LAMP, sprites.frame("furniture_lamp")},
                {ItemType::FURNITURE_RUG, sprites.frame("furniture_rug")},
                {ItemType::FURNITURE_PLANT, sprites.frame("furniture_plant")},
                {ItemType::FURNITURE_PAINTING, sprites.frame("furniture_painting")},
                {ItemType::FURNITURE_VASE, sprites.frame("furniture_vase")},
                {ItemType::FURNITURE_BOX, sprites.frame("furniture_box")},
                {ItemType::FURNITURE_SIGN, sprites.frame("furniture_sign")},
                {ItemType::FURNITURE_SMALL_BENCH, sprites.frame("furniture_bench")},
                {ItemType::FURNITURE_DECORATION, sprites.frame("furniture_deco")},
                {ItemType::FURNITURE_SHRUB, sprites.frame("furniture_shrub")},
                {ItemType::FURNITURE_STATUE, sprites.frame("furniture_statue")},
        },
        animations{
                {"idle", Animation({0}, 1000)},
                {"walk", Animation({0, 1, 0, 2}, WALK_FRAME_MS)},
                {"tool", Animation({0, 1, 2, 3, 4}, ACTION_MS / 5, false)},
                {"water", Animation({0, 1}, ACTION_MS / 2, false)},
                {"sword", Animation({0, 1, 2, 3, 4, 5}, ACTION_MS / 6, false)},
                {"ghost", Animation({0, 1, 2, 3}, GHOST_FRAME_MS, false)},
        } {}


void PlayerSprite::update_state(AnimState& st, const PlayerSnapshot& player, uint32_t now) {
    if (player.is_fainted) {
        st.action.clear();
        st.animator.play("ghost", now);
        return;
    }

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
    if (!update_action(st, player, now)) {
        st.animator.play(moving ? "walk" : "idle", now);
    }
}

float PlayerSprite::held_item_scale(const SDL2pp::Rect& sprite) {
    return std::min(ITEM_SCALE, ITEM_MAX_PX / std::max(sprite.w, sprite.h));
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

    if (player.is_fainted) {
        d.layers.push_back(ghost.layer(SDL2pp::Point(0, 0), Direction::DOWN, st.animator.frame(now),
                                       GHOST_OFFSET));
        return d;
    }

    d.flip = (st.facing == Direction::LEFT) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    const Pose pose = pose_of(st, now);
    const ItemType item = static_cast<ItemType>(player.equipped_item_id);
    const std::optional<HeldTool> tool = held_tool(item, pose);

    // El orden de las capas es el orden de dibujo, lo primero queda atras
    if (tool && tool->behind) {
        d.layers.push_back(tool->layer);
    }
    add_body(d, player.appearance, pose);
    if (tool && !tool->behind) {
        d.layers.push_back(tool->layer);
    }
    add_held_item(d, item, pose);
    add_head(d, player.appearance, pose);
    return d;
}

PlayerSprite::Pose PlayerSprite::pose_of(const AnimState& st, uint32_t now) const {
    Pose pose;
    pose.dir = st.facing;
    pose.side = (st.facing == Direction::LEFT) ? Direction::RIGHT : st.facing;
    pose.col = st.animator.frame(now);
    pose.bob = (pose.col == 0) ? 0 : 1;
    pose.acting = action_bodies.count(st.action) > 0;
    pose.action = st.action;
    pose.head = pose.acting ? HEAD_OFFSET.at(st.action).at(pose.side).at(pose.col) :
                              SDL2pp::Point(0, pose.bob);
    return pose;
}

std::optional<PlayerSprite::HeldTool> PlayerSprite::held_tool(ItemType item,
                                                              const Pose& pose) const {
    const auto tool = tools.find(item);
    if (tool == tools.end()) {
        return std::nullopt;
    }

    if (!pose.acting) {
        const SDL2pp::Point hand = TOOL_OFFSET.at(pose.dir);
        Layer layer = tool->second.layer(SDL2pp::Point(0, 0), pose.dir, TOOL_CELL.at(pose.dir),
                                         SDL2pp::Point(hand.x, hand.y + pose.bob));
        layer.scale = TOOL_SCALE;
        return HeldTool{layer, false};
    }

    const auto poses = TOOL_POSE.find(pose.action);
    if (poses == TOOL_POSE.end()) {
        return std::nullopt;
    }
    const ToolPose& frame = poses->second.at(pose.side).at(pose.col);
    Layer layer = tool->second.layer(SDL2pp::Point(0, 0), pose.dir, frame.cell, frame.offset);
    layer.angle = frame.angle;
    layer.scale = TOOL_SCALE;
    return HeldTool{layer, frame.behind};
}

void PlayerSprite::add_body(Drawable& d, const PlayerAppearance& a, const Pose& pose) const {
    const Sheet& body_sheet = pose.acting ? action_bodies.at(pose.action) : body;
    const Sheet& pants_sheet = pose.acting ? action_pants.at(pose.action) : pants;
    const SDL2pp::Point body_origin = pose.acting ? ACTION_BODY_ORIGIN : BODY_ORIGIN;
    const SDL2pp::Point arms_origin = pose.acting ? ACTION_ARMS_ORIGIN : ARMS_ORIGIN;
    const SDL2pp::Point pants_cell = pose.acting ? ACTION_PANTS_CELL : PANTS_CELL;

    d.layers.push_back(body_sheet.layer(body_origin, pose.dir, pose.col));
    d.layers.push_back(
            pants_sheet.layer(grid_origin(a.pants, PANTS_COLUMNS, pants_cell), pose.dir, pose.col));
    d.layers.push_back(shirts.layer(grid_origin(a.shirt, SHIRT_COLUMNS, SHIRT_CELL), pose.dir, 0,
                                    SHIRT_OFFSET + pose.head));
    d.layers.push_back(body_sheet.layer(arms_origin, pose.dir, pose.col));
}

void PlayerSprite::add_held_item(Drawable& d, ItemType item, const Pose& pose) const {
    const auto held_item = held_items.find(item);
    if (held_item == held_items.end() || pose.acting) {
        return;
    }

    const SDL2pp::Point hand = ITEM_OFFSET.at(pose.dir);
    Layer held = held_item->second;
    held.scale = held_item_scale(held.src);
    // centrado en la mano: no todos los sprites miden un tile
    const int margin_x = static_cast<int>((TILE_SIZE * ITEM_SCALE - held.src.w * held.scale) / 2);
    const int margin_y = static_cast<int>((TILE_SIZE * ITEM_SCALE - held.src.h * held.scale) / 2);
    held.offset = SDL2pp::Point(hand.x + margin_x, hand.y + pose.bob + margin_y);
    d.layers.push_back(held);
}

void PlayerSprite::add_head(Drawable& d, const PlayerAppearance& a, const Pose& pose) const {
    d.layers.push_back(hairs.layer(grid_origin(a.hair, HAIR_COLUMNS, HAIR_CELL), pose.dir, 0,
                                   HAIR_OFFSET + pose.head));
    if (a.hat > 0) {  // 0 = sin sombrero
        d.layers.push_back(hats.layer(grid_origin(a.hat - 1, HAT_COLUMNS, HAT_CELL), pose.dir, 0,
                                      HAT_OFFSET + pose.head));
    }
}

bool PlayerSprite::update_action(AnimState& st, const PlayerSnapshot& player, uint32_t now) {
    const bool acting = player.current_action == static_cast<uint8_t>(PlayerAction::USE_TOOL);
    const bool started = acting && st.last_action != player.current_action;
    st.last_action = player.current_action;

    const auto it = ACTION_OF.find(static_cast<ItemType>(player.equipped_item_id));
    if (!acting || it == ACTION_OF.end()) {
        st.action.clear();
        return false;
    }

    st.action = it->second;
    if (started) {
        st.animator.restart(st.action, now);
    } else {
        st.animator.play(st.action, now);
    }
    return true;
}
