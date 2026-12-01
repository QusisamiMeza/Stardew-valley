#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../common/protocol/protocol_enums.h"

// Filas de las tablas: solo datos. Las reglas que los interpretan estan en el
// modelo (Crop, Animal, MineralRock).

// Un tipo de mineral de la mazmorra.
struct MineralData {
    ItemType type = ItemType::NONE;
    std::string name;
    uint8_t hits_required = 1;
    uint16_t min_room_level = 1;       // Oro sólo aparece desde sala 5
    uint8_t break_chance_percent = 0;  // Lapislázuli: 15% de romperse sin producto
    uint8_t orc_ambush_percent = 0;    // Plata: 10% de alertar manada de orcos
    // Peso relativo de aparicion entre los minerales de la sala: mas alto, mas comun.
    uint8_t spawn_weight = 1;
};

// Un tipo de cultivo.
struct CropData {
    // Lo que crece en la celda de la Farm.
    CropType type;
    const char* name;

    // Lo que el jugador lleva en el inventario: la semilla que planta y el
    // producto que cosecha.
    ItemType seed;
    ItemType product;
    uint8_t waterings_per_day;
    uint8_t days_to_harvest;

    // Dias hasta la cosecha siguiente sin volver a plantar (la frutilla).
    // Cero significa que la celda queda vacia al cosechar.
    uint8_t regrow_days;

    // La papa sigue creciendo aunque se le saltee un riego del dia.
    bool tolerates_skipped_watering;
};

// Un tipo de animal de la granja.
struct AnimalData {
    AnimalType type;
    const char* name;
    ItemType product;
    uint8_t production_interval_days;
    bool requires_interaction;
    uint8_t max_per_farm;
};

using MineralTable = std::unordered_map<ItemType, MineralData>;
// Ordenadas por el enum: asi las semillas iniciales y el catalogo de Marnie
// salen siempre en el mismo orden.
using CropTable = std::map<CropType, CropData>;
using AnimalTable = std::map<AnimalType, AnimalData>;

// Catalogos del juego: como se comporta cada tipo de mineral, cultivo y animal.
// Salen de game_data.toml con GameDataParser; lo que el archivo no trae
// conserva estos valores por defecto. Los precios no van aca: estan en
// [prices] y [animals] del config, igual que los de cada producto.
struct GameData {
    MineralTable minerals;
    CropTable crops;
    AnimalTable animals;

    // Semillas de cada cultivo con las que empieza un jugador nuevo.
    uint8_t starting_seeds_per_crop = 5;

    // Lo que vende Robin, en orden: muestra 7 por dia y rota al dia siguiente.
    std::vector<ItemType> robin_catalog = {
            ItemType::CHEST,
            ItemType::FURNITURE_TABLE,
            ItemType::FURNITURE_CHAIR,
            ItemType::FURNITURE_LAMP,
            ItemType::FURNITURE_RUG,
            ItemType::FURNITURE_PLANT,
            ItemType::FURNITURE_PAINTING,
            ItemType::FURNITURE_VASE,
            ItemType::FURNITURE_BOX,
            ItemType::FURNITURE_SIGN,
            ItemType::FURNITURE_SMALL_BENCH,
            ItemType::FURNITURE_DECORATION,
            ItemType::FURNITURE_SHRUB,
            ItemType::FURNITURE_STATUE,
    };

    GameData() {
        add_default_minerals();
        add_default_crops();
        add_default_animals();
    }

private:
    void add_default_minerals() {
        // Pesos de aparicion 50 / 30 / 15 / 5: antes de la sala 5 no hay oro y los
        // otros tres se reparten en proporcion (~53% / ~32% / ~16%).
        minerals[ItemType::COAL] = MineralData{.type = ItemType::COAL,
                                               .name = "Carbon",
                                               .hits_required = 1,
                                               .min_room_level = 1,
                                               .break_chance_percent = 0,
                                               .orc_ambush_percent = 0,
                                               .spawn_weight = 50};
        minerals[ItemType::LAPIS] = MineralData{.type = ItemType::LAPIS,
                                                .name = "Lapislazuli",
                                                .hits_required = 2,
                                                .min_room_level = 1,
                                                .break_chance_percent = 15,
                                                .orc_ambush_percent = 0,
                                                .spawn_weight = 30};
        minerals[ItemType::SILVER] = MineralData{.type = ItemType::SILVER,
                                                 .name = "Plata",
                                                 .hits_required = 3,
                                                 .min_room_level = 1,
                                                 .break_chance_percent = 0,
                                                 .orc_ambush_percent = 10,
                                                 .spawn_weight = 15};
        minerals[ItemType::GOLD] = MineralData{.type = ItemType::GOLD,
                                               .name = "Oro",
                                               .hits_required = 4,
                                               .min_room_level = 5,
                                               .break_chance_percent = 0,
                                               .orc_ambush_percent = 0,
                                               .spawn_weight = 5};
    }

    void add_default_crops() {
        crops[CropType::STRAWBERRY] = CropData{.type = CropType::STRAWBERRY,
                                               .name = "frutilla",
                                               .seed = ItemType::STRAWBERRY_SEED,
                                               .product = ItemType::STRAWBERRY,
                                               .waterings_per_day = 2,
                                               .days_to_harvest = 4,
                                               .regrow_days = 2,
                                               .tolerates_skipped_watering = false};
        crops[CropType::GREEN_ONION] = CropData{.type = CropType::GREEN_ONION,
                                                .name = "cebolla de verdeo",
                                                .seed = ItemType::GREEN_ONION_SEED,
                                                .product = ItemType::GREEN_ONION,
                                                .waterings_per_day = 3,
                                                .days_to_harvest = 2,
                                                .regrow_days = 0,
                                                .tolerates_skipped_watering = false};
        crops[CropType::POTATO] = CropData{.type = CropType::POTATO,
                                           .name = "papa",
                                           .seed = ItemType::POTATO_SEED,
                                           .product = ItemType::POTATO,
                                           .waterings_per_day = 2,
                                           .days_to_harvest = 3,
                                           .regrow_days = 0,
                                           .tolerates_skipped_watering = true};
        crops[CropType::PUMPKIN] = CropData{.type = CropType::PUMPKIN,
                                            .name = "calabaza",
                                            .seed = ItemType::PUMPKIN_SEED,
                                            .product = ItemType::PUMPKIN,
                                            .waterings_per_day = 1,
                                            .days_to_harvest = 7,
                                            .regrow_days = 0,
                                            .tolerates_skipped_watering = false};
    }

    void add_default_animals() {
        animals[AnimalType::COW] = AnimalData{.type = AnimalType::COW,
                                              .name = "vaca",
                                              .product = ItemType::MILK,
                                              .production_interval_days = 2,
                                              .requires_interaction = true,
                                              .max_per_farm = 5};
        animals[AnimalType::HEN] = AnimalData{.type = AnimalType::HEN,
                                              .name = "gallina",
                                              .product = ItemType::EGG,
                                              .production_interval_days = 1,
                                              .requires_interaction = false,
                                              .max_per_farm = 10};
    }
};

#endif  // GAME_DATA_H
