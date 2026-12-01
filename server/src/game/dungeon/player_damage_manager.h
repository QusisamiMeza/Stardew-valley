#ifndef PLAYER_DAMAGE_MANAGER_H
#define PLAYER_DAMAGE_MANAGER_H

#include <cstdint>
#include <unordered_set>

#include "../player.h"

class EnemyManager;

class PlayerDamageManager {
public:
    PlayerDamageManager();
    ~PlayerDamageManager() = default;

    PlayerDamageManager(PlayerDamageManager&&) noexcept = default;
    PlayerDamageManager& operator=(PlayerDamageManager&&) noexcept = default;

    void damage_player(Player& victim, uint16_t damage, EnemyManager& enemies);
    void damage_player(Player& victim, uint16_t damage);

    void notify_vampires_about_blood(const Player& victim, EnemyManager& enemies);

    bool player_received_damage(uint32_t player_id) const;
    void clear_player_damage_record(uint32_t player_id);
    void clear();

    PlayerDamageManager(const PlayerDamageManager&) = delete;
    PlayerDamageManager& operator=(const PlayerDamageManager&) = delete;


private:
    std::unordered_set<uint32_t> damaged_players;
};

#endif  // PLAYER_DAMAGE_MANAGER_H
