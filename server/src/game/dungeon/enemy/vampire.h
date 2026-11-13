#ifndef VAMPIRE_H
#define VAMPIRE_H

#include <cstdint>
#include <vector>

#include "enemy.h"

enum class VampireGender { MALE, FEMALE };

/*
 Vampiro. Del enunciado:
   - Combate: cuerpo a cuerpo
   - Dificultad: alta
   - Spawnean: en pareja, una vampira y un vampiro
   - La vampira es mas rapida, el vampiro golpea mas fuerte
   - Al morir uno, el otro entra en frenesi y duplica su habilidad especial
   - Particularidad: al morir, si un jugador muere o queda gravemente herido
     cerca, cae sangre y revive pasados unos segundos
*/
class Vampire: public Enemy {
public:
    Vampire(uint32_t enemy_id, uint32_t group_id, uint16_t room_level, VampireGender gender,
            Position start, const EnemyConfig& stats):
            Enemy(enemy_id, group_id, room_level,
                  gender == VampireGender::FEMALE ? EnemyType::FEMALE_VAMPIRE :
                                                    EnemyType::MALE_VAMPIRE,
                  start, stats),
            base_speed(stats.speed),
            base_damage(stats.damage),
            revive_delay(stats.revive_delay) {}

    // Para avisarle a su pareja que se murio.
    void bind_partner(Vampire* other);

    // Llamado por la sala/mapa cuando cae sangre cerca de su cadaver.
    void notify_blood_nearby() override;

    EnemyState get_state() const override;

protected:
    void on_death(std::vector<ItemDropped>& drops) override;
    void update_dead(float delta_time) override;

private:
    bool is_in_frenzy() const;

    void refresh_stats();

    // TODO: puntero crudo a otro enemigo: queda colgado si la sala se limpia.
    Vampire* partner = nullptr;
    bool reviving_by_blood = false;
    float base_speed;
    uint16_t base_damage;
    float revive_delay;
    float revive_timer = 0.0f;
};

#endif  // VAMPIRE_H
