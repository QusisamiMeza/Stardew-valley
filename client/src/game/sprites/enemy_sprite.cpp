#include "enemy_sprite.h"

#include <cmath>
#include <numeric>
#include <string>
#include <vector>

#include "../../constants.h"

namespace {

constexpr float MOVE_EPSILON = 0.001f;
constexpr uint32_t MOVE_GRACE_MS = 150;
constexpr uint32_t HURT_MS = 300;
constexpr uint32_t SKULL_FRAME_MS = 150;
constexpr int SKULL_FRAMES = 4;

struct ClipDef {
    std::string name;
    uint32_t frame_ms;
    bool loop;
};

const std::unordered_map<EnemyAction, ClipDef> CLIPS{
        {EnemyAction::IDLE, {"idle", 150, true}},     {EnemyAction::WALK, {"walk", 100, true}},
        {EnemyAction::ATTACK, {"attack", 80, false}}, {EnemyAction::HURT, {"hurt", 60, false}},
        {EnemyAction::DEATH, {"death", 100, false}},
};

// La calavera no esta porque no tiene hoja de estados, es separado
const std::vector<EnemyType> SHEET_TYPES{EnemyType::SKELETON, EnemyType::ORC,
                                         EnemyType::MALE_VAMPIRE, EnemyType::FEMALE_VAMPIRE};

std::vector<int> frame_indices(int count) {
    std::vector<int> indices(count);
    std::iota(indices.begin(), indices.end(), 0);
    return indices;
}

}  // namespace

EnemySprite::EnemySprite(const SpriteCatalog& sprites): sprites(sprites) {
    for (const EnemyType type: SHEET_TYPES) {
        for (const auto& [action, clip]: CLIPS) {
            sheets[type].emplace(action, sprites.enemy_sheet(type, action));
            const int frames = sprites.enemy_def(type, action).frames;
            animations[type].emplace(clip.name,
                                     Animation(frame_indices(frames), clip.frame_ms, clip.loop));
        }
    }
}

void EnemySprite::update_state(AnimState& st, const EnemySnapshot& enemy, uint32_t now) {
    if (enemy.direction == Direction::LEFT) {
        st.face_left = true;
    } else if (enemy.direction == Direction::RIGHT) {
        st.face_left = false;
    }

    if (!st.initialized) {
        st.last_x = enemy.pos_x;
        st.last_y = enemy.pos_y;
        st.last_health = enemy.health_percent;
        st.initialized = true;
    }

    const bool changed = std::fabs(enemy.pos_x - st.last_x) > MOVE_EPSILON ||
                         std::fabs(enemy.pos_y - st.last_y) > MOVE_EPSILON;
    if (changed) {
        st.last_move_tick = now;
        st.last_x = enemy.pos_x;
        st.last_y = enemy.pos_y;
    }

    if (enemy.health_percent < st.last_health) {
        st.hurt_until = now + HURT_MS;
    }
    st.last_health = enemy.health_percent;

    if (enemy.health_percent == 0) {
        st.action = EnemyAction::DEATH;
    } else if (now < st.hurt_until) {
        st.action = EnemyAction::HURT;
    } else if (st.last_move_tick != 0 && (now - st.last_move_tick) < MOVE_GRACE_MS) {
        st.action = EnemyAction::WALK;
    } else {
        st.action = EnemyAction::IDLE;
    }
    st.animator.play(CLIPS.at(st.action).name, now);
}

Drawable EnemySprite::make_skull(const Camera& camera, const EnemySnapshot& enemy,
                                 uint32_t now) const {
    const int index = static_cast<int>(now / SKULL_FRAME_MS) % SKULL_FRAMES + 1;
    const Layer layer = sprites.frame("skull_" + std::to_string(index));

    const int width = layer.src.w * SPRITE_SCALE;
    const int height = layer.src.h * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(enemy.pos_x, enemy.pos_y);

    Drawable d;
    d.sort_y = enemy.pos_y;
    d.dst = SDL2pp::Rect(feet.x - width / 2, feet.y - height, width, height);
    d.layers.push_back(layer);
    return d;
}

Drawable EnemySprite::make_drawable(const Camera& camera, const EnemySnapshot& enemy,
                                    uint32_t now) {
    if (enemy.type == EnemyType::SKULL) {
        return make_skull(camera, enemy, now);
    }

    const uint64_t key = (static_cast<uint64_t>(enemy.zone_id) << 32) | enemy.enemy_id;
    AnimState& st = states.try_emplace(key, animations.at(enemy.type)).first->second;
    update_state(st, enemy, now);

    const EnemyAction action = st.action;
    const Layer layer =
            sheets.at(enemy.type)
                    .at(action)
                    .layer(SDL2pp::Point(0, 0), Direction::DOWN, st.animator.frame(now));

    const int width = layer.src.w * SPRITE_SCALE;
    const int height = layer.src.h * SPRITE_SCALE;
    const SDL2pp::Point feet = camera.world_to_screen(enemy.pos_x, enemy.pos_y);

    Drawable d;
    d.sort_y = enemy.pos_y;
    d.dst = SDL2pp::Rect(feet.x - width / 2, feet.y - height, width, height);
    d.flip = st.face_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    d.layers.push_back(layer);
    return d;
}
