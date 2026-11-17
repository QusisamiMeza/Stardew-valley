#include "player.h"

#include <algorithm>
#include <cmath>
#include <utility>

// Huella del jugador en tiles. Más ancha que profunda.
//  Creo que debería salir de Game Config, será TODOeado.
constexpr float HALFWIDTH = 0.3f;
constexpr float DEPTH = 0.3f;

Player::Player(uint32_t id, std::string name, PlayerAppearance appearance, uint16_t zone_id,
               Position start, const PlayerConfig& config):
        id(id),
        player_name(std::move(name)),
        appearance(appearance),
        body(start, Hitbox(HALFWIDTH, DEPTH), zone_id),
        vitals(config.life, config.life, config.energy, config.energy),
        speed(config.speed),
        sword_damage(config.sword_damage) {}

float Player::sign_of_axis(float axis_value) const {
    if (axis_value > 0.0f) {
        return 1.0f;
    }
    if (axis_value < 0.0f) {
        return -1.0f;
    }
    return 0.0f;
}

Position Player::sanitize_move_input(const MoveInput& input) const {
    return Position(sign_of_axis(input.dir_x), sign_of_axis(input.dir_y));
}

Direction Player::direction_from_vector(const Position& direction_vector) const {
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

void Player::set_facing(Direction dir) { body.facing = dir; }

PlayerSave Player::to_save() const {
    PlayerSave save;
    save.username = username;
    save.name = player_name;
    save.appearance = appearance;
    save.pos_x = body.pos.x;
    save.pos_y = body.pos.y;
    save.zone_id = body.player_zone_id;
    save.facing = body.facing;
    save.health_current = vitals.get_health();
    save.health_max = vitals.get_max_health();
    save.energy_current = vitals.get_energy();
    save.energy_max = vitals.get_max_energy();
    save.gold = gold;
    save.equipped_slot = equipped_slot;
    save.bed_slot = bed_slot;
    save.inventory.assign(slots.begin(), slots.end());
    return save;
}

void Player::restore_from_save(const PlayerSave& save) {
    username = save.username;
    vitals.restore_state(save.health_current, save.health_max, save.energy_current,
                         save.energy_max);
    gold = save.gold;
    equipped_slot = save.equipped_slot < INVENTORY_SIZE ? save.equipped_slot : 0;
    bed_slot = save.bed_slot;
    body.pos = Position(save.pos_x, save.pos_y);
    body.player_zone_id = save.zone_id;
    body.facing = save.facing;

    for (std::size_t i = 0; i < INVENTORY_SIZE; ++i) {
        if (i < save.inventory.size()) {
            slots[i] = save.inventory[i];
        } else {
            slots[i] = InventorySlot{ItemType::NONE, 0};
        }
    }
}

const std::string& Player::name() const { return player_name; }

const PlayerAppearance& Player::get_appearance() const { return appearance; }

uint32_t Player::get_id() const { return id; }

uint16_t Player::zone_id() const { return body.player_zone_id; }

Position Player::position() const { return body.pos; }

Body& Player::get_body() { return body; }

const Body& Player::get_body() const { return body; }

uint16_t Player::get_damage() const {
    if (vitals.is_badly_hurt() || vitals.is_exhausted()) {
        return std::max(1, sword_damage / 2);
    }
    return sword_damage;
}

void Player::set_health(uint16_t amount) { vitals.set_health(amount); }
uint16_t Player::get_health() const { return vitals.get_health(); }
uint16_t Player::get_max_health() const { return vitals.get_max_health(); }

void Player::set_energy(uint16_t amount) { vitals.set_energy(amount); }
uint16_t Player::get_energy() const { return vitals.get_energy(); }
uint16_t Player::get_max_energy() const { return vitals.get_max_energy(); }

void Player::boost_vitality(uint16_t percentage) { vitals.boost_max_stats(percentage); }

void Player::restore_half() { vitals.restore_half(); }

void Player::restore_full() { vitals.restore_full(); }

std::optional<uint16_t> Player::get_bed_slot() const { return bed_slot; }

void Player::set_bed_slot(std::optional<uint16_t> slot) { bed_slot = slot; }

void Player::add_gold(uint32_t amount) { gold += amount; }

void Player::remove_gold(uint32_t amount) {
    if (amount >= gold) {
        gold = 0;
    } else {
        gold -= amount;
    }
}

uint32_t Player::get_gold() const { return gold; }

void Player::set_zone_id(uint16_t new_zone) { body.player_zone_id = new_zone; }

bool Player::is_portal_latched() const { return portal_latched; }

void Player::set_portal_latched(bool latched) { portal_latched = latched; }

void Player::set_move_input(const MoveInput& input) {
    // Siempre se pisa, incluso con (0, 0): ese es el "stop".
    move_dir = sanitize_move_input(input);
    refresh_facing();
}

void Player::refresh_facing() {
    // Si esta quieto, facing no se toca y sigue mirando hacia donde miraba.
    // Durante una accion tampoco: el sprite no gira a mitad del golpe.
    if (is_moving() && !is_action_in_progress()) {
        body.facing = direction_from_vector(move_dir);
    }
}
// TODO: debería ir también en body.h para ser usado por los enemies
Position Player::next_position(float delta_seconds) const {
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

void Player::set_position(Position new_pos) { body.pos = new_pos; }

namespace {

// Pasa del sobrante a la pila lo que quepa hasta MAX_UNITS.
void fill_slot(InventorySlot& slot, uint32_t& left) {
    if (slot.quantity >= MAX_UNITS) {
        return;
    }
    const uint32_t room = static_cast<uint32_t>(MAX_UNITS - slot.quantity);
    const uint32_t moved = std::min(room, left);
    slot.quantity = static_cast<uint8_t>(slot.quantity + moved);
    left -= moved;
}

}  // namespace

uint32_t Player::add_item(ItemType type, uint32_t quantity, uint8_t quality) {
    if (type == ItemType::NONE || quantity == 0) {
        return 0;
    }

    uint32_t left = quantity;

    // El enunciado apila por tipo Y calidad: dos frutillas de calidad distinta
    // ocupan dos slots. Y primero se completan las pilas empezadas, porque si
    // no el inventario se fragmenta y se llena antes de los 9 tipos distintos.
    for (InventorySlot& slot: slots) {
        if (left == 0) {
            break;
        }
        if (slot.type == type && slot.quality == quality) {
            fill_slot(slot, left);
        }
    }

    // Lo que sobro abre slots nuevos, y puede necesitar mas de uno.
    for (InventorySlot& slot: slots) {
        if (left == 0) {
            break;
        }
        if (slot.type == ItemType::NONE) {
            slot.type = type;
            slot.quality = quality;
            slot.quantity = 0;
            fill_slot(slot, left);
        }
    }

    return left;
}

uint32_t Player::available_space_for(ItemType type, uint8_t quality) const {
    if (type == ItemType::NONE) {
        return 0;
    }

    uint32_t capacity = 0;
    for (const InventorySlot& slot: slots) {
        if (slot.type == type && slot.quality == quality) {
            if (slot.quantity < MAX_UNITS) {
                capacity += static_cast<uint32_t>(MAX_UNITS - slot.quantity);
            }
        } else if (slot.type == ItemType::NONE) {
            capacity += static_cast<uint32_t>(MAX_UNITS);
        }
    }
    return capacity;
}

bool Player::consume_equipped() {
    InventorySlot& slot = slots[equipped_slot];
    if (slot.type == ItemType::NONE || slot.quantity == 0 || is_tool(slot.type)) {
        return false;
    }

    --slot.quantity;
    if (slot.quantity == 0) {
        slot = InventorySlot{};
    }
    return true;
}

uint32_t Player::count_item(ItemType type) const {
    uint32_t total = 0;
    for (const InventorySlot& slot: slots) {
        if (slot.type == type) {
            // cppcheck-suppress useStlAlgorithm
            total += static_cast<uint32_t>(slot.quantity);
        }
    }
    return total;
}

uint32_t Player::count_item(ItemType type, Quality minimum_quality) const {
    uint32_t total = 0;
    const uint8_t min_qual = static_cast<uint8_t>(minimum_quality);
    for (const InventorySlot& slot: slots) {
        if (slot.type == type && slot.quality >= min_qual) {
            // cppcheck-suppress useStlAlgorithm
            total += static_cast<uint32_t>(slot.quantity);
        }
    }
    return total;
}

bool Player::remove_item(ItemType type, uint32_t quantity) {
    if (quantity == 0) {
        return true;
    }

    if (count_item(type) < quantity) {
        return false;
    }

    uint32_t remaining_to_remove = quantity;
    for (InventorySlot& slot: slots) {
        if (remaining_to_remove == 0) {
            break;
        }

        if (slot.type != type) {
            continue;
        }

        if (slot.quantity <= remaining_to_remove) {
            remaining_to_remove -= slot.quantity;
            slot = InventorySlot{};
        } else {
            slot.quantity = static_cast<uint8_t>(slot.quantity - remaining_to_remove);
            remaining_to_remove = 0;
        }
    }

    return true;
}

bool Player::remove_item(ItemType type, uint32_t quantity, Quality minimum_quality) {
    if (quantity == 0) {
        return true;
    }

    if (count_item(type, minimum_quality) < quantity) {
        return false;
    }

    const uint8_t min_qual = static_cast<uint8_t>(minimum_quality);
    uint32_t remaining_to_remove = quantity;
    for (InventorySlot& slot: slots) {
        if (remaining_to_remove == 0) {
            break;
        }

        if (slot.type != type || slot.quality < min_qual) {
            continue;
        }

        if (slot.quantity <= remaining_to_remove) {
            remaining_to_remove -= slot.quantity;
            slot = InventorySlot{};
        } else {
            slot.quantity = static_cast<uint8_t>(slot.quantity - remaining_to_remove);
            remaining_to_remove = 0;
        }
    }

    return true;
}

ItemType Player::get_current_tool() const { return slots[equipped_slot].type; }

const InventorySlot& Player::get_equipped_slot() const { return slots[equipped_slot]; }

bool Player::is_tool(ItemType type) const {
    return std::find(STARTING_TOOLS.begin(), STARTING_TOOLS.end(), type) != STARTING_TOOLS.end();
}

bool Player::can_be_gifted(ItemType type) const { return type != ItemType::NONE && !is_tool(type); }

void Player::start_action(PlayerAction action, float duration_seconds) {
    current_action = action;
    action_time_left = duration_seconds;
    pending_tool_use = std::nullopt;
    tool_trigger_time_left = 0.0f;
}

void Player::schedule_tool_use(PendingToolUse use, float trigger_seconds) {
    pending_tool_use = std::move(use);
    tool_trigger_time_left = trigger_seconds;
}

std::optional<PendingToolUse> Player::update_action(float delta_seconds) {
    if (current_action == PlayerAction::NONE) {
        return std::nullopt;
    }

    std::optional<PendingToolUse> fired;

    // Trigger a la mitad de la animación: se dispara una sola vez.
    if (pending_tool_use && tool_trigger_time_left > 0.0f) {
        tool_trigger_time_left -= delta_seconds;
        if (tool_trigger_time_left <= 0.0f) {
            fired = std::move(pending_tool_use);
            pending_tool_use = std::nullopt;
        }
    }

    // Fin de animación: limpiar acción.
    action_time_left -= delta_seconds;
    if (action_time_left <= 0.0f) {
        current_action = PlayerAction::NONE;
        action_time_left = 0.0f;
    }

    return fired;
}

bool Player::is_action_in_progress() const { return current_action != PlayerAction::NONE; }

void Player::spend_energy(uint16_t amount) { vitals.spend_energy(amount); }

void Player::take_damage(uint16_t amount) { vitals.take_damage(amount); }

bool Player::is_unconscious() const { return vitals.is_unconscious(); }

uint8_t Player::get_health_percent() const { return vitals.health_percent(); }

void Player::select_slot(uint8_t slot) {
    if (is_action_in_progress()) {
        return;
    }
    if (slot >= INVENTORY_SIZE) {
        return;
    }

    equipped_slot = slot;
}

bool Player::is_moving() const { return move_dir.x != 0.0f || move_dir.y != 0.0f; }

PlayerSnapshot Player::to_snapshot() const {
    PlayerSnapshot snapshot{};
    snapshot.player_id = id;
    snapshot.appearance = appearance;
    snapshot.pos_x = body.pos.x;
    snapshot.pos_y = body.pos.y;
    snapshot.zone_id = body.player_zone_id;
    snapshot.health_percent = vitals.health_percent();
    snapshot.energy_percent = vitals.energy_percent();
    snapshot.direction = body.facing;
    snapshot.current_action = static_cast<uint8_t>(current_action);
    snapshot.equipped_item_id = static_cast<uint8_t>(slots[equipped_slot].type);
    snapshot.gold = gold;
    return snapshot;
}

Inventory Player::to_inventory() const {
    Inventory inventory;
    inventory.player_id = id;
    inventory.equipped_slot = equipped_slot;
    inventory.slots.assign(slots.begin(), slots.end());
    return inventory;
}
