#ifndef ENEMY_SPRITE_H
#define ENEMY_SPRITE_H

#include <unordered_map>

#include "../render/camera.h"
#include "../render/drawable.h"
#include "messages/enemy_snapshot.h"

#include "animator.h"
#include "sheet.h"
#include "sprite_catalog.h"

class EnemySprite {
private:
    struct AnimState {
        explicit AnimState(const AnimationSet& set): animator(set) {}

        bool face_left = false;
        Animator animator;
    };

    const SpriteCatalog& sprites;
    std::unordered_map<EnemyType, std::unordered_map<EnemyAction, Sheet>> sheets;
    std::unordered_map<EnemyType, AnimationSet> animations;
    std::unordered_map<uint64_t, AnimState> states;  // por (zona, enemigo)

    void update_state(AnimState& st, const EnemySnapshot& enemy, uint32_t now);
    Drawable make_skull(const Camera& camera, const EnemySnapshot& enemy, uint32_t now) const;

public:
    explicit EnemySprite(const SpriteCatalog& sprites);

    EnemySprite(const EnemySprite&) = delete;
    EnemySprite& operator=(const EnemySprite&) = delete;

    Drawable make_drawable(const Camera& camera, const EnemySnapshot& enemy, uint32_t now);
};

#endif
