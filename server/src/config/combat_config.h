#ifndef COMBAT_CONFIG_H
#define COMBAT_CONFIG_H

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "../../../common/protocol/protocol_enums.h"

#include "config_types.h"

struct CombatConfig {
    uint16_t weapon_damage = 1;
    std::unordered_map<EnemyType, EnemyConfig> enemies;

    // Cantidad de cada trampa por sala: se sortea entre min y max (ambos incluidos).
    uint8_t min_spikes_per_room = 2;
    uint8_t max_spikes_per_room = 5;
    uint8_t min_flamethrowers_per_room = 2;
    uint8_t max_flamethrowers_per_room = 5;
    uint16_t trap_damage = 5;
    float trap_active_duration = 1.5f;
    float trap_inactive_duration = 5.0f;
    float trap_damage_interval = 0.5f;

    CombatConfig() {
        EnemyConfig skeleton;
        skeleton.life = 20;
        skeleton.damage = 5;
        skeleton.speed = 2.0f;
        skeleton.revive_delay = 10.0f;
        enemies[EnemyType::SKELETON] = skeleton;

        EnemyConfig orc;
        orc.life = 40;
        orc.damage = 10;
        orc.speed = 2.5f;
        orc.min_room_level = 3;
        orc.group_min = 3;
        orc.group_max = 6;
        enemies[EnemyType::ORC] = orc;

        EnemyConfig vampire;
        vampire.life = 70;
        vampire.damage = 15;
        vampire.speed = 3.0f;
        vampire.revive_delay = 8.0f;
        vampire.min_room_level = 6;
        // En pareja: una vampira y un vampiro.
        vampire.group_min = 2;
        vampire.group_max = 2;

        // El vampiro golpea mas fuerte.
        EnemyConfig male_vampire = vampire;
        male_vampire.damage = 22;
        enemies[EnemyType::MALE_VAMPIRE] = male_vampire;

        // La vampira es mas rapida.
        EnemyConfig female_vampire = vampire;
        female_vampire.speed = 4.5f;
        enemies[EnemyType::FEMALE_VAMPIRE] = female_vampire;

        EnemyConfig skull;
        // No puede ser asesinada: su vida no se usa, descarta el dano.
        skull.life = 1;
        skull.damage = 8;
        skull.speed = 1.5f;
        // Tira de lejos, asi que frena antes y necesita ver mas lejos todavia.
        skull.attack_reach = 5.0f;
        skull.aggro_range = 8.0f;
        skull.attack_cooldown = 2.0f;
        skull.projectile_speed = 6.0f;
        enemies[EnemyType::SKULL] = skull;
    }

    // Los parametros del tipo, o el fallback si nadie lo configuro.
    EnemyConfig for_type(EnemyType type) const {
        const auto it = enemies.find(type);
        return it != enemies.end() ? it->second : EnemyConfig();
    }

    std::vector<EnemyType> for_level(uint16_t room_level) const {
        std::vector<EnemyType> availables;

        for (const auto& [type, stats]: enemies) {
            if (room_level >= stats.min_room_level) {
                availables.push_back(type);
            }
        }
        return availables;
    }
};

#endif  // COMBAT_CONFIG_H
