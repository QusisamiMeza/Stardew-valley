#include "projectile_manager.h"

#include <utility>

#include "enemy_manager.h"
#include "player_damage_manager.h"

ProjectileManager::ProjectileManager()
    : projectiles(), next_projectile_id(1) {}

void ProjectileManager::add_projectile(Projectile proj) {
    proj.id = next_projectile_id++;
    projectiles.push_back(std::move(proj));
}

void ProjectileManager::advance(float delta_time, const Zone& zone, PlayerRegistry& players,
                                 const MovementSystem& movement,
                                 PlayerDamageManager& damage_manager, EnemyManager& enemies) {
    std::vector<Projectile> surviving;
    for (std::size_t i = 0; i < projectiles.size(); ++i) {
        projectiles[i].update(delta_time);

        if (!zone.contains(projectiles[i].body.pos.x, projectiles[i].body.pos.y) ||
            movement.overlaps_blocked_tile(zone, projectiles[i].body)) {
            continue;
        }

        bool hit_player = false;
        for (auto& [id, player]: players.all()) {
            (void)id;
            if (player.is_unconscious()) {
                continue;
            }
            if (projectiles[i].body.collides_with(player.get_body())) {
                damage_manager.damage_player(player, projectiles[i].damage, enemies);
                hit_player = true;
                break;
            }
        }

        if (!hit_player) {
            surviving.push_back(projectiles[i]);
        }
    }

    projectiles = std::move(surviving);
}

void ProjectileManager::clear_projectiles_and_reset_ids() {
    projectiles.clear();
    next_projectile_id = 1;
}

const std::vector<Projectile>& ProjectileManager::get_projectiles() const {
    return projectiles;
}
