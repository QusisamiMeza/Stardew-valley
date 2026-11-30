#include "mineral_catalog.h"

MineralCatalog::MineralCatalog() { initialize_definitions(); }

void MineralCatalog::initialize_definitions() {
    // Pesos de aparicion 50 / 30 / 15 / 5: antes de la sala 5 no hay oro y los
    // otros tres se reparten en proporcion (~53% / ~32% / ~16%).

    // Carbón: muy común, poco tiempo (1 hit), 10 oro
    register_mineral({
            ItemType::COAL, "Carbon",
            1,   // hits
            10,  // precio
            1,   // nivel mínimo de sala
            0,   // prob. rotura
            0,   // prob. orcos
            50   // peso de aparicion
    });

    // Lapislázuli: medianamente común, medio (2 hits), 40 oro, 15% rotura
    register_mineral({
            ItemType::LAPIS, "Lapislazuli",
            2,   // hits
            40,  // precio
            1,   // nivel mínimo
            15,  // prob. rotura 15%
            0,   // prob. orcos
            30   // peso de aparicion
    });

    // Plata: poco común, alto (3 hits), 50 oro, 10% orcos
    register_mineral({
            ItemType::SILVER, "Plata",
            3,   // hits
            50,  // precio
            1,   // nivel mínimo
            0,   // prob. rotura
            10,  // prob. orcos 10%
            15   // peso de aparicion
    });

    // Oro: extremadamente raro, muy alto (4 hits), 80 oro, aparece a partir de sala 5
    register_mineral({
            ItemType::GOLD, "Oro",
            4,   // hits
            80,  // precio
            5,   // nivel mínimo: sala 5
            0,   // prob. rotura
            0,   // prob. orcos
            5    // peso de aparicion
    });
}

void MineralCatalog::register_mineral(const MineralData& data) {
    minerals_by_type.emplace(data.type, data);
}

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
