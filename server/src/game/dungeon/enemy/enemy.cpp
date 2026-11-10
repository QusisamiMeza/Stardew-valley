#include "enemy.h"

#include <cmath>

EnemyType Enemy::get_type() const { return type; }

uint16_t Enemy::get_damage() const { return damage; }

uint16_t Enemy::get_zone_id() const { return body.player_zone_id; }

void Enemy::set_zone_id(uint16_t new_zone) { body.player_zone_id = new_zone; }

Position Enemy::position() const { return body.pos; }

const Body& Enemy::get_body() const { return body; }

void Enemy::set_position(Position new_pos) { body.pos = new_pos; }

void Enemy::move_towards(Position target) {
    set_move_dir(Position(target.x - body.pos.x, target.y - body.pos.y));
}

void Enemy::set_move_dir(Position direction) {
    // Siempre se pisa, incluso con (0, 0): ese es el "stop".
    move_dir = sanitize_direction(direction);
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
    const float length = std::sqrt(move_dir.x * move_dir.x + move_dir.y * move_dir.y);

    if (length == 0.0f) {
        return body.pos;
    }

    const float normalized_x = move_dir.x / length;
    const float normalized_y = move_dir.y / length;
    Position pos = body.pos;
    return Position(pos.x + normalized_x * step, pos.y + normalized_y * step);
}

bool Enemy::is_moving() const { return move_dir.x != 0.0f || move_dir.y != 0.0f; }

bool Enemy::is_alive() const { return !vitals.is_unconscious(); }

void Enemy::chase(Position new_prey) {
    prey = new_prey;
    prey_set = true;
}

void Enemy::forget_prey() {
    prey_set = false;
    stop();
}

bool Enemy::has_prey() const { return prey_set; }

Position Enemy::get_prey() const { return prey; }

bool Enemy::is_prey_within(float reach) const {
    if (!prey_set) {
        return false;
    }
    const float dx = prey.x - body.pos.x;
    const float dy = prey.y - body.pos.y;
    return (dx * dx) + (dy * dy) <= reach * reach;
}

float Enemy::sign_of_axis(float axis_value) const {
    if (axis_value > 0.0f) {
        return 1.0f;
    }
    if (axis_value < 0.0f) {
        return -1.0f;
    }
    return 0.0f;
}

Position Enemy::sanitize_direction(Position direction) const {
    return Position(sign_of_axis(direction.x), sign_of_axis(direction.y));
}

Direction Enemy::direction_from_vector(const Position& direction_vector) const {
    if (direction_vector.x > 0.0f) {
        return Direction::RIGHT;
    }
    if (direction_vector.x < 0.0f) {
        return Direction::LEFT;
    }
    if (direction_vector.y > 0.0f) {
        return Direction::DOWN;
    }
    return Direction::UP;
}
