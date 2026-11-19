#ifndef BED_MANAGER_H
#define BED_MANAGER_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../utils/position.h"
#include "../utils/tile_pos.h"

class Zone;

struct BedSlot {
    uint16_t slot_id = 0;
    TilePos bed_tile;
    Position wake_position;
    std::string assigned_player;
};

// Gestiona la asignacion de camas en la cabaña para cada jugador.
class BedManager {
public:
    BedManager();

    BedManager(const BedManager&) = delete;
    BedManager& operator=(const BedManager&) = delete;
    BedManager(BedManager&&) noexcept = default;
    BedManager& operator=(BedManager&&) noexcept = default;

    // Inicializa las camas usando la entidad de cama de la zona de la casa (si existe),
    // o valores por defecto.
    void initialize(const Zone* house_zone);

    // Asigna el primer slot libre al jugador, o retorna su slot si ya tenia uno.
    std::optional<uint16_t> assign_bed(const std::string& player_name);

    // Registra una asignacion existente (por ejemplo, desde un save).
    void register_bed_assignment(uint16_t slot, const std::string& player_name);

    // Retorna el slot asignado al jugador, o std::nullopt si no tiene.
    std::optional<uint16_t> find_bed_by_player(const std::string& player_name) const;

    // Retorna la posicion para despertar junto a la cama.
    Position get_wake_position(uint16_t slot) const;

    // Retorna la celda de la cama para verificar si el jugador durmio en ella.
    TilePos get_bed_tile(uint16_t slot) const;

    // Determina si el slot es valido dentro del rango de camas.
    bool is_valid_slot(uint16_t slot) const;

    std::size_t total_beds() const;

private:
    std::vector<BedSlot> slots;
};

#endif  // BED_MANAGER_H
