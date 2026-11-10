#ifndef ENEMY_H
#define ENEMY_H

#include <cstdint>

#include "../../../../../common/protocol/protocol_enums.h"
#include "../../utils/body.h"
#include "../../utils/position.h"
#include "../../utils/vitality.h"

inline const Hitbox ENEMY_HITBOX = Hitbox();

class Enemy {
public:
    virtual ~Enemy() = default;

    EnemyType get_type() const;
    uint16_t get_damage() const;
    uint16_t get_zone_id() const;
    void set_zone_id(uint16_t new_zone);
    Position position() const;
    const Body& get_body() const;
    void set_position(Position new_pos);
    void move_towards(Position target);
    void set_move_dir(Position direction);
    void stop();
    void refresh_facing();
    Position next_position(float delta_seconds) const;
    bool is_moving() const;
    bool is_alive() const;


    void chase(Position new_prey);
    void forget_prey();

    virtual void update(float delta_time) = 0;
    // Un enemigo que nunca muere descarta el daño recibido.
    virtual void take_damage(uint16_t amount) = 0;

    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;
    Enemy(Enemy&&) = default;
    Enemy& operator=(Enemy&&) = default;

protected:
    Enemy(EnemyType type, Position start, const Vitality& vitals, float speed, uint16_t damage):
            body(start, ENEMY_HITBOX), vitals(vitals), damage(damage), type(type), speed(speed) {}

    // para despues tirar el attack, hay uno que ataca a distancia y otros cuerpo a cuerpo.
    virtual bool is_close_to_other(const Body& other) const = 0;
    // para que el enemigo haga algo cuando muere (ej. dropear items, etc.)
    virtual void on_death() = 0;

    bool has_prey() const;
    Position get_prey() const;
    // El rango lo pone cada enemigo: el cuerpo a cuerpo su alcance de golpe, la
    // calavera el de sus llamas.
    bool is_prey_within(float reach) const;

    Body body;
    Vitality vitals;
    uint16_t damage;

private:
    EnemyType type;
    // Hacia donde se mueve AHORA. (0, 0) significa quieto.
    Position move_dir = Position(0.0f, 0.0f);
    float speed;
    float action_time_left = 0.0f;

    Position prey = Position(0.0f, 0.0f);
    bool prey_set = false;

    float sign_of_axis(float axis_value) const;
    // TODO: se repite estas dos funciones en player y acá: puede ir a un namespace.
    // Cada eje de la direccion se reduce a -1, 0 o 1; se permiten diagonales.
    Position sanitize_direction(Position direction) const;

    // Precondicion: direction_vector no es (0, 0).
    Direction direction_from_vector(const Position& direction_vector) const;
};

#endif  // ENEMY_H
