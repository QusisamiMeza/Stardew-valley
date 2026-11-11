#ifndef VAMPIRE_H
#define VAMPIRE_H

#include <cstdint>
#include <vector>

#include "enemy.h"

enum class VampireRole { MALE, FEMALE };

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
    Vampire(uint32_t enemy_id, uint32_t group_id, uint16_t room_level, VampireRole role,
            Position start, const EnemyConfig& stats):
            Enemy(enemy_id, group_id, room_level, EnemyType::VAMPIRE, start, stats),
            role(role),
            revive_delay(stats.revive_delay) {
        // En el cuerpo y no en la lista: speed y damage son de la base, que ya
        // se construyo con los valores comunes a la pareja.
        apply_role_bonus(stats.special_multiplier);
    }

    // Para avisarle a su pareja que se murio.
    void bind_partner(Vampire* other);

    void enter_frenzy();

    // Llamado por la sala/mapa cuando cae sangre cerca de su cadaver.
    void notify_blood_nearby();

protected:
    void on_death(std::vector<ItemDropped>& drops) override;
    void update_dead(float delta_time) override;

private:
    // El unico lugar que sabe cual es la habilidad especial de cada rol: la
    // usa el ctor para la ventaja de base y el frenesi para duplicarla.
    void apply_role_bonus(float factor);

    VampireRole role;
    // TODO: puntero crudo a otro enemigo: queda colgado si la sala se limpia.
    Vampire* partner = nullptr;
    bool in_frenzy = false;
    bool reviving_by_blood = false;
    float revive_delay;
    float revive_timer = 0.0f;
};

#endif  // VAMPIRE_H
