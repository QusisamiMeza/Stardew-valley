#ifndef MINERAL_CATALOG_H
#define MINERAL_CATALOG_H

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "../../../../common/protocol/protocol_enums.h"
#include "../../config/game_data.h"

#include "mineral_data.h"

// Los minerales que pueden aparecer en la mazmorra, con los datos que vienen
// de GameData (game_data.toml).
class MineralCatalog {
public:
    explicit MineralCatalog(const MineralTable& minerals);

    ~MineralCatalog() = default;

    // Retorna la información del mineral o nullopt si no existe.
    std::optional<MineralData> get_data(ItemType type) const;

    // Determina si un mineral es válido para spawnear en un nivel de sala dado.
    bool can_spawn_in_room(ItemType type, uint16_t room_level) const;

    // Devuelve una lista de tipos de minerales disponibles para un nivel de sala.
    std::vector<ItemType> available_types_for_room(uint16_t room_level) const;

    MineralCatalog(const MineralCatalog&) = delete;
    MineralCatalog& operator=(const MineralCatalog&) = delete;

    MineralCatalog(MineralCatalog&&) noexcept = default;
    MineralCatalog& operator=(MineralCatalog&&) noexcept = default;

private:
    MineralTable minerals_by_type;
};

#endif  // MINERAL_CATALOG_H
