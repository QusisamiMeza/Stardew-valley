#include "enemy_sprite.h"

#include <algorithm>
#include <numeric>
#include <string>
#include <vector>

#include "../../constants.h"

namespace {

constexpr uint32_t SKULL_FRAME_MS = 150;
constexpr int SKULL_FRAMES = 4;

struct ClipDef {
    std::string name;
    uint32_t total_ms;  // cada frame dura total_ms / frames
    bool loop;
};

// total_ms de ATTACK y HURT coincide con lo que dura la accion en el servidor
const std::unordered_map<EnemyAction, ClipDef> CLIPS{
        {EnemyAction::IDLE, {"idle", 900, true}},      {EnemyAction::MOVE, {"move", 800, true}},
        {EnemyAction::ATTACK, {"attack", 400, false}}, {EnemyAction::HURT, {"hurt", 250, false}},
        {EnemyAction::DEATH, {"death", 700, false}},
};

// La calavera no esta porque no tiene hojas por accion, se dibuja aparte
const std::vector<EnemyType> SHEET_TYPES{EnemyType::SKELETON, EnemyType::ORC,
                                         EnemyType::MALE_VAMPIRE, EnemyType::FEMALE_VAMPIRE};

std::vector<int> frame_indices(int count) {
    std::vector<int> indices(count);
    std::iota(indices.begin(), indices.end(), 0);
    return indices;
}

const std::unordered_map<EnemyType, SDL_Color> TINTS{
        {EnemyType::MALE_VAMPIRE, {120, 160, 255, 255}},
        {EnemyType::FEMALE_VAMPIRE, {255, 110, 110, 255}},
};

}  // namespace

EnemySprite::EnemySprite(const SpriteCatalog& sprites): sprites(sprites) {
    for (const EnemyType type: SHEET_TYPES) {
        for (const auto& [action, clip]: CLIPS) {
            sheets[type].emplace(action, sprites.enemy_sheet(type, action));
            const int frames = sprites.enemy_def(type, action).frames;
            const uint32_t frame_ms = std::max<uint32_t>(1, clip.total_ms / frames);
            animations[type].emplace(clip.name,
                                     Animation(frame_indices(frames), frame_ms, clip.loop));
        }
    }
}

void EnemySprite::update_state(AnimState& st, const EnemySnapshot& enemy, uint32_t now) {
    if (enemy.direction == Direction::LEFT) {
        st.face_left = true;
    } else if (enemy.direction == Direction::RIGHT) {
        st.face_left = false;
    }
    st.animator.play(CLIPS.at(enemy.action).name, now);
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

    Layer layer = sheets.at(enemy.type)
                          .at(enemy.action)
                          .layer(SDL2pp::Point(0, 0), Direction::DOWN, st.animator.frame(now));

    const auto tint = TINTS.find(enemy.type);
    if (tint != TINTS.end()) {
        layer.tint = tint->second;
    }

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
