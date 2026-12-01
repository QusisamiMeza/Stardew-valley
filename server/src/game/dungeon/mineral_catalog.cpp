#include "mineral_catalog.h"

MineralCatalog::MineralCatalog(const MineralTable& minerals): minerals_by_type(minerals) {}

std::optional<MineralData> MineralCatalog::get_data(ItemType type) const {
    const auto it = minerals_by_type.find(type);
    if (it == minerals_by_type.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool MineralCatalog::can_spawn_in_room(ItemType type, uint16_t room_level) const {
    const auto data_opt = get_data(type);
    if (!data_opt.has_value()) {
        return false;
    }
    return room_level >= data_opt->min_room_level;
}

std::vector<ItemType> MineralCatalog::available_types_for_room(uint16_t room_level) const {
    std::vector<ItemType> available;
    for (const auto& [type, data]: minerals_by_type) {
        if (room_level >= data.min_room_level) {
            available.push_back(type);
        }
    }
    return available;
}
