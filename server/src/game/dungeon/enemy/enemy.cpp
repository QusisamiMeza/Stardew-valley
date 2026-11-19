#include "enemy.h"

#include <algorithm>
#include <cmath>

uint32_t Enemy::get_id() const { return enemy_id; }

EnemyType Enemy::get_type() const { return type; }

uint8_t Enemy::health_percent() const { return vitals.health_percent(); }

uint16_t Enemy::get_damage() const { return damage; }

uint16_t Enemy::get_zone_id() const { return body.player_zone_id; }

void Enemy::set_zone_id(uint16_t new_zone) { body.player_zone_id = new_zone; }

Position Enemy::position() const { return body.pos; }

const Body& Enemy::get_body() const { return body; }

Body& Enemy::get_body() { return body; }

void Enemy::set_position(Position new_pos) { body.pos = new_pos; }

void Enemy::move_towards(Position target) {
    set_move_dir(Position(target.x - body.pos.x, target.y - body.pos.y));
}

void Enemy::update(float delta_time, std::mt19937& gen) {
    if (action_time_left > 0.0f) {
        action_time_left = std::max(0.0f, action_time_left - delta_time);
    }
    if (attack_time_left > 0.0f) {
        attack_time_left = std::max(0.0f, attack_time_left - delta_time);
    }
    if (hurt_time_left > 0.0f) {
        hurt_time_left = std::max(0.0f, hurt_time_left - delta_time);
    }

    if (!is_alive()) {
        update_dead(delta_time);
        return;
    }

    if (approach_prey(attack_reach)) {
        perform_attack(gen);
    }
}


void Enemy::take_damage(uint16_t amount, uint32_t player_id, std::mt19937& gen) {
    if (!is_alive()) {
        return;
    }

    vitals.take_damage(amount);
    if (is_alive()) {
        hurt_time_left = 0.25f;
        return;
    }

    hurt_time_left = 0.0f;
    attack_time_left = 0.0f;
    action_time_left = 0.0f;
    stop();
    std::vector<ItemDropped> drops;
    std::uniform_int_distribution<int> chance_dist(1, 100);
    if (chance_dist(gen) <= 50) {  // 50% prob dropear oro
        drops.push_back(
                {ItemType::GOLD, 1,
                 TilePos(static_cast<uint16_t>(body.pos.x), static_cast<uint16_t>(body.pos.y))});
    }

    on_death(drops, gen);
    pending_death_event =
            DeathEvent{enemy_id, type, room_level, spawn_group_id, player_id, std::move(drops)};
}

void Enemy::perform_attack(std::mt19937& /*gen*/) {
    if (action_time_left > 0.0f) {
        return;
    }
    // Deja el golpe listo: el dano lo aplica quien ve a los Player.
    pending_melee_hit = damage;
    action_time_left = attack_cooldown;
    attack_time_left = std::min(attack_cooldown, 0.4f);
}

std::optional<Projectile> Enemy::pop_projectile() {
    return std::exchange(pending_projectile, std::nullopt);
}

std::optional<uint16_t> Enemy::pop_melee_hit() {
    return std::exchange(pending_melee_hit, std::nullopt);
}

std::optional<DeathEvent> Enemy::pop_death_event() {
    return std::exchange(pending_death_event, std::nullopt);
}

void Enemy::set_move_dir(Position direction) {
    // Siempre se pisa, incluso con (0, 0): ese es el "stop".
    move_dir = normalized(direction);
    refresh_facing();
}

void Enemy::stop() { set_move_dir(Position(0.0f, 0.0f)); }

void Enemy::refresh_facing() {
    // Si esta quieto, facing no se toca y sigue mirando hacia donde miraba.
    if (is_moving()) {
        body.facing = direction_from_vector(move_dir);
    }
}

Position Enemy::next_position(float delta_seconds) const {
    const float step = speed * delta_seconds;
    return Position(body.pos.x + (move_dir.x * step), body.pos.y + (move_dir.y * step));
}

bool Enemy::is_moving() const { return move_dir.x != 0.0f || move_dir.y != 0.0f; }

bool Enemy::is_alive() const { return !vitals.is_unconscious(); }

void Enemy::chase(const Body& prey_body) {
    prey = prey_body.pos;
    prey_zone_id = prey_body.player_zone_id;
    prey_set = true;
}

void Enemy::forget_prey() {
    prey_set = false;
    stop();
}

bool Enemy::has_prey() const { return prey_set; }

Position Enemy::get_prey() const { return prey; }

bool Enemy::is_prey_within(float reach) const {
    if (!prey_set || body.player_zone_id != prey_zone_id) {
        return false;
    }
    const float dx = prey.x - body.pos.x;
    const float dy = prey.y - body.pos.y;
    return (dx * dx) + (dy * dy) <= reach * reach;
}

bool Enemy::approach_prey(float attack_reach) {
    if (is_prey_within(attack_reach)) {
        stop();
        return true;
    }

    if (is_prey_within(aggro_range)) {
        move_towards(get_prey());
        return false;
    }

    // Lejos o sin presa: is_prey_within ya da false cuando no hay presa.
    stop();
    return false;
}

Direction Enemy::direction_from_vector(const Position& direction_vector) const {
    // Gana el eje dominante
    if (std::abs(direction_vector.x) > std::abs(direction_vector.y)) {
        return direction_vector.x > 0.0f ? Direction::RIGHT : Direction::LEFT;
    }
    return direction_vector.y > 0.0f ? Direction::DOWN : Direction::UP;
}

EnemyAction Enemy::get_action() const {
    if (!is_alive()) {
        return EnemyAction::DEATH;
    }
    if (hurt_time_left > 0.0f) {
        return EnemyAction::HURT;
    }
    if (attack_time_left > 0.0f) {
        return EnemyAction::ATTACK;
    }
    if (is_moving()) {
        return EnemyAction::MOVE;
    }
    return EnemyAction::NONE;
}

EnemySnapshot Enemy::to_snapshot() const {
    const Position pos = position();
    return EnemySnapshot{
            get_id(), get_zone_id(),    get_type(),  pos.x,
            pos.y,    health_percent(), body.facing, get_action(),
            get_state(),
    };
}
