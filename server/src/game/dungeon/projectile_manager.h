#ifndef PROJECTILE_MANAGER_H
#define PROJECTILE_MANAGER_H

#include <cstdint>
#include <vector>

#include "../movement_system.h"
#include "../player_registry.h"
#include "../utils/body.h"
#include "../utils/position.h"
#include "enemy/enemy.h"
#include "map/zone.h"

class EnemyManager;
class PlayerDamageManager;

class ProjectileManager {
public:
    ProjectileManager();
    ~ProjectileManager() = default;

    ProjectileManager(ProjectileManager&&) noexcept = default;
    ProjectileManager& operator=(ProjectileManager&&) noexcept = default;

    void add_projectile(Projectile proj);

    void advance(float delta_time, const Zone& zone, PlayerRegistry& players,
                 const MovementSystem& movement, PlayerDamageManager& damage_manager,
                 EnemyManager& enemies);

    void clear_projectiles_and_reset_ids();

    const std::vector<Projectile>& get_projectiles() const;

    ProjectileManager(const ProjectileManager&) = delete;
    ProjectileManager& operator=(const ProjectileManager&) = delete;

private:
    std::vector<Projectile> projectiles;
    uint32_t next_projectile_id;
};

#endif  // PROJECTILE_MANAGER_H
