#include "player.h"
#include <cmath>

namespace {

// Solo importa el signo. Un NaN no es mayor ni menor que cero, asi que da 0.
float sign_of_axis(float axis_value) {
    if (axis_value > 0.0f) {
        return 1.0f;
    }
    if (axis_value < 0.0f) {
        return -1.0f;
    }
    return 0.0f;
}

// Cada eje se reduce a -1, 0 o 1. Se permiten diagonales.
Position sanitize_move_input(const MoveInput& input) {
    return Position(sign_of_axis(input.dir_x), sign_of_axis(input.dir_y));
}

// Precondicion: direction_vector no es (0, 0).
Direction direction_from_vector(const Position& direction_vector) {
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

}  // namespace

Player::Player(uint32_t id, Position start): id(id), pos(start) {}

void Player::set_move_input(const MoveInput& input) {
    // Siempre se pisa, incluso con (0, 0): ese es el "stop".
    move_dir = sanitize_move_input(input);

    // Si esta quieto, facing no se toca y sigue mirando hacia donde miraba.
    if (is_moving()) {
        facing = direction_from_vector(move_dir);
    }
}

Position Player::next_position(float delta_seconds) const {
    const float step = speed * delta_seconds;
    const float length = std::sqrt(move_dir.x * move_dir.x + move_dir.y * move_dir.y);

    if (length == 0.0f) {
        return pos;
    }

    const float normalized_x = move_dir.x / length;
    const float normalized_y = move_dir.y / length;
    return Position(pos.x + normalized_x * step, pos.y + normalized_y * step);
}

void Player::set_position(Position new_pos) { pos = new_pos; }


bool Player::is_moving() const {
    return move_dir.x != 0.0f || move_dir.y != 0.0f;
}

PlayerSnapshot Player::to_snapshot() const {
    PlayerSnapshot snapshot{};
    snapshot.player_id = id;
    snapshot.pos_x = pos.x;
    snapshot.pos_y = pos.y;
    snapshot.health_percent = 100;
    snapshot.energy_percent = 100;
    snapshot.direction = facing;
    snapshot.current_action = 0;
    snapshot.equipped_item_id = 0;
    return snapshot;
}