#include "player_damage_manager.h"

#include "enemy/enemy.h"

#include "enemy_manager.h"

PlayerDamageManager::PlayerDamageManager(): damaged_players() {}

void PlayerDamageManager::damage_player(Player& victim, uint16_t damage, EnemyManager& enemies) {
    damage_player(victim, damage);
    notify_vampires_about_blood(victim, enemies);
}

void PlayerDamageManager::damage_player(Player& victim, uint16_t damage) {
    victim.take_damage(damage);
    damaged_players.insert(victim.get_id());
}

// cppcheck-suppress constParameterReference
void PlayerDamageManager::notify_vampires_about_blood(const Player& victim, EnemyManager& enemies) {
    if (victim.get_health_percent() > 20) {
        return;
    }

    for (const auto& enemy: enemies.get_enemies()) {
        if (enemy != nullptr && !enemy->is_alive()) {
            enemy->notify_blood_nearby();
        }
    }
}

bool PlayerDamageManager::player_received_damage(uint32_t player_id) const {
    return damaged_players.contains(player_id);
}

void PlayerDamageManager::clear_player_damage_record(uint32_t player_id) {
    damaged_players.erase(player_id);
}

void PlayerDamageManager::clear() { damaged_players.clear(); }
