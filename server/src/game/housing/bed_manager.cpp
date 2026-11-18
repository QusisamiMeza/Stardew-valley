#include "bed_manager.h"

#include <cmath>
#include <optional>

#include "map/zone.h"

BedManager::BedManager(): slots() { initialize(nullptr); }

void BedManager::initialize(const Zone* house_zone) {
    std::vector<std::string> assigned(4, "");
    for (std::size_t i = 0; i < slots.size() && i < 4; ++i) {
        assigned[i] = slots[i].assigned_player;
    }

    slots.clear();
    slots.reserve(4);

    std::vector<const EntitySpawn*> bed_entities;
    if (house_zone != nullptr) {
        for (const EntitySpawn& entity: house_zone->entities()) {
            if (entity.kind == EntityKind::BED) {
                bed_entities.push_back(&entity);
            }
        }
    }

    if (bed_entities.size() >= 4) {
        for (uint16_t i = 0; i < 4; ++i) {
            const float x = bed_entities[static_cast<std::size_t>(i)]->x;
            const float y = bed_entities[static_cast<std::size_t>(i)]->y;
            const auto tile_x = static_cast<uint16_t>(std::floor(x));
            const auto tile_y = static_cast<uint16_t>(std::floor(y));
            const Position wake_pos(x, y + 1.0f);
            slots.push_back(BedSlot{i, TilePos(tile_x, tile_y), wake_pos,
                                    assigned[static_cast<std::size_t>(i)]});
        }
        return;
    }

    float base_x = 5.5f;
    float base_y = 2.5f;

    if (!bed_entities.empty()) {
        base_x = bed_entities[0]->x;
        base_y = bed_entities[0]->y;
    }

    for (uint16_t i = 0; i < 4; ++i) {
        const float x = base_x - static_cast<float>(i);
        const float y = base_y;
        const auto tile_x = static_cast<uint16_t>(std::floor(x));
        const auto tile_y = static_cast<uint16_t>(std::floor(y));
        const Position wake_pos(x, y + 1.0f);
        slots.push_back(BedSlot{i, TilePos(tile_x, tile_y), wake_pos,
                                assigned[static_cast<std::size_t>(i)]});
    }
}

std::optional<uint16_t> BedManager::assign_bed(const std::string& player_name) {
    if (player_name.empty()) {
        return std::nullopt;
    }

    const std::optional<uint16_t> existing_slot = find_bed_by_player(player_name);
    if (existing_slot.has_value()) {
        return existing_slot;
    }

    for (std::size_t index = 0; index < slots.size(); ++index) {
        BedSlot& current_slot = slots[index];
        if (current_slot.assigned_player.empty()) {
            current_slot.assigned_player = player_name;
            return current_slot.slot_id;
        }
    }

    return std::nullopt;
}

void BedManager::register_bed_assignment(uint16_t slot, const std::string& player_name) {
    if (!is_valid_slot(slot)) {
        return;
    }
    const std::size_t index = static_cast<std::size_t>(slot);
    slots[index].assigned_player = player_name;
}

std::optional<uint16_t> BedManager::find_bed_by_player(const std::string& player_name) const {
    if (player_name.empty()) {
        return std::nullopt;
    }

    for (std::size_t index = 0; index < slots.size(); ++index) {
        const BedSlot& current_slot = slots[index];
        if (current_slot.assigned_player == player_name) {
            return current_slot.slot_id;
        }
    }

    return std::nullopt;
}

Position BedManager::get_wake_position(uint16_t slot) const {
    if (!is_valid_slot(slot)) {
        // Posicion de fallback dentro de la casa
        return Position(5.5f, 3.5f);
    }
    const std::size_t index = static_cast<std::size_t>(slot);
    return slots[index].wake_position;
}

TilePos BedManager::get_bed_tile(uint16_t slot) const {
    if (!is_valid_slot(slot)) {
        return TilePos(5, 2);
    }
    const std::size_t index = static_cast<std::size_t>(slot);
    return slots[index].bed_tile;
}

bool BedManager::is_valid_slot(uint16_t slot) const {
    const std::size_t index = static_cast<std::size_t>(slot);
    return index < slots.size();
}

std::size_t BedManager::total_beds() const { return slots.size(); }
