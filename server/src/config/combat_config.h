#ifndef COMBAT_CONFIG_H
#define COMBAT_CONFIG_H

#include <cstdint>
#include <unordered_map>

#include "../../../common/protocol/protocol_enums.h"

#include "config_types.h"

struct CombatConfig {
    uint16_t weapon_damage = 1;
    std::unordered_map<EnemyType, EnemyConfig> enemies;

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
        // La vampira es mas rapida y el vampiro golpea mas fuerte.
        vampire.special_multiplier = 1.5f;
        vampire.min_room_level = 6;
        // En pareja: una vampira y un vampiro.
        vampire.group_min = 2;
        vampire.group_max = 2;
        enemies[EnemyType::VAMPIRE] = vampire;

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
};

#endif  // COMBAT_CONFIG_H
