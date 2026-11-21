#ifndef ENEMY_H
#define ENEMY_H

#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../../../../common/protocol/messages/enemy_snapshot.h"
#include "../../../../../common/protocol/messages/projectile_snapshot.h"
#include "../../../../../common/protocol/protocol_enums.h"
#include "../../../config/config_types.h"
#include "../../utils/body.h"
#include "../../utils/position.h"
#include "../../utils/tile_pos.h"
#include "../../utils/vitality.h"

inline const Hitbox ENEMY_HITBOX = Hitbox();


struct ItemDropped {
    ItemType item = ItemType::PICKAXE;
    uint16_t quantity = 0;
    // Creo que podría ser Position y ya
    // problema para mañana
    TilePos tile;
};

// TODO: Sacar a su propio archivo
struct Projectile {
    uint32_t id = 0;
    Body body = Body(Position(), Hitbox(0.15f, 0.15f), 0);
    Position direction = Position();
    float speed = 0.0f;
    uint16_t damage = 0;
    ProjectileType type = ProjectileType::BLUE_FLAME;

    void update(float delta_time) {
        body.pos.x += direction.x * speed * delta_time;
        body.pos.y += direction.y * speed * delta_time;
    }

    ProjectileSnapshot to_snapshot() const {
        ProjectileSnapshot snapshot;
        snapshot.projectile_id = id;
        snapshot.zone_id = body.player_zone_id;
        snapshot.type = type;
        snapshot.pos_x = body.pos.x;
        snapshot.pos_y = body.pos.y;
        return snapshot;
    }
};


struct DeathEvent {
    uint32_t enemy_id = 0;
    EnemyType type = EnemyType::SKELETON;
    uint16_t room_level = 0;      // 1..10 (para los 3 esqueletos de salas consecutivas)
    uint32_t spawn_group_id = 0;  // Identifica la manada de orcos o la pareja de vampiros
    uint32_t player_id = 0;
    std::vector<ItemDropped> drops;
};

class Enemy {
public:
    virtual ~Enemy() = default;

    uint32_t get_id() const;
    EnemyType get_type() const;
    uint8_t health_percent() const;
    uint16_t get_damage() const;
    uint16_t get_zone_id() const;
    void set_zone_id(uint16_t new_zone);
    Position position() const;
    const Body& get_body() const;
    Body& get_body();
    void set_position(Position new_pos);
    void move_towards(Position target);
    void set_move_dir(Position direction);
    void stop();
    void refresh_facing();
    Position next_position(float delta_seconds) const;
    bool is_moving() const;
    bool is_alive() const;

    EnemyAction get_action() const;
    virtual EnemyState get_state() const { return EnemyState::NONE; }

    void chase(const Body& prey_body);
    void forget_prey();

    // El motor es el de la sala: lo usan los drops y el ataque de la calavera.
    virtual void update(float delta_time, std::mt19937& gen);
    // Un enemigo que nunca muere descarta el daño recibido.
    virtual void take_damage(uint16_t amount, uint32_t player_id, std::mt19937& gen);
    virtual void notify_blood_nearby() {}

    EnemySnapshot to_snapshot() const;

    std::optional<DeathEvent> pop_death_event();

    // Golpe cuerpo a cuerpo listo para aplicar, con su daño. A quien le pega lo
    // sabe el sistema: es el mismo Player que le paso a chase().
    std::optional<uint16_t> pop_melee_hit();
    std::optional<Projectile> pop_projectile();

    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;
    Enemy(Enemy&&) = default;
    Enemy& operator=(Enemy&&) = default;

protected:
    // Todos los numeros salen del EnemyConfig
    Enemy(uint32_t id, uint32_t group_id, uint16_t room_level, EnemyType type, Position start,
          const EnemyConfig& stats):
            body(start, ENEMY_HITBOX),
            vitals(stats.life, stats.life),
            speed(stats.speed),
            damage(stats.damage),
            attack_reach(stats.attack_reach),
            aggro_range(stats.aggro_range),
            attack_cooldown(stats.attack_cooldown),
            enemy_id(id),
            spawn_group_id(group_id),
            room_level(room_level),
            type(type) {}

    virtual void perform_attack(std::mt19937& gen);

    // Lo que hace estando muerto: el que no revive no hace nada.
    virtual void update_dead(float /*delta_time*/) {}

    // Para dropear items o avisarle a otro enemigo. Por defecto no dropea nada.
    virtual void on_death(std::vector<ItemDropped>& /*drops*/, std::mt19937& /*gen*/) {}

    bool has_prey() const;
    Position get_prey() const;
    bool is_prey_within(float reach) const;
    bool approach_prey(float attack_reach);

    Body body;
    Vitality vitals;
    float speed;
    uint16_t damage;
    float attack_reach;
    float aggro_range;
    float attack_cooldown;
    float action_time_left = 0.0f;
    float attack_time_left = 0.0f;
    float hurt_time_left = 0.0f;
    std::optional<Projectile> pending_projectile = std::nullopt;

private:
    uint32_t enemy_id = 0;
    uint32_t spawn_group_id = 0;  // Identifica la manada de orcos o la pareja de vampiros
    uint16_t room_level = 0;      // 1..10 (para los 3 esqueletos de salas consecutivas)
    EnemyType type;
    // Unitaria, o (0, 0) si esta quieto: la invariante la fija set_move_dir.
    Position move_dir = Position(0.0f, 0.0f);

    Position prey = Position(0.0f, 0.0f);
    uint16_t prey_zone_id = 0;
    bool prey_set = false;

    // opcional porque no todos mueren
    std::optional<DeathEvent> pending_death_event = std::nullopt;

    std::optional<uint16_t> pending_melee_hit = std::nullopt;

    // Precondicion: direction_vector no es (0, 0).
    Direction direction_from_vector(const Position& direction_vector) const;
};

#endif  // ENEMY_H
