#include "game_data_parser.h"

#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../game/utils/item_container.h"

GameData GameDataParser::load(const std::string& path) const {
    const toml::table root = reader.read_file(path, "datos del juego");
    try {
        return parse_table(root);
    } catch (const GameConfigParseError& err) {
        throw GameConfigParseError("Error en datos del juego '" + path + "': " + err.what());
    }
}

GameData GameDataParser::parse(const std::string& toml_content) const {
    try {
        const toml::table root = toml::parse(toml_content);
        return parse_table(root);
    } catch (const toml::parse_error& err) {
        throw GameConfigParseError("Error al parsear datos del juego TOML: " +
                                   std::string(err.description()));
    }
}

GameData GameDataParser::parse_table(const toml::table& root) const {
    for (const auto& [key, node]: root) {
        const std::string section(key.str());
        if (section != "minerals" && section != "crops" && section != "animals" &&
            section != "starting_inventory" && section != "robin") {
            throw GameConfigParseError("Seccion desconocida en datos del juego: [" + section + "]");
        }
    }

    GameData data;
    parse_minerals(root, data.minerals);
    parse_crops(root, data.crops);
    parse_animals(root, data.animals);
    parse_starting_inventory(root, data);
    parse_robin(root, data.robin_catalog);
    return data;
}

void GameDataParser::parse_minerals(const toml::table& root, MineralTable& minerals) const {
    const toml::table* table = reader.section(root, "minerals");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string mineral_name(key.str());
        const ItemType type = parse_mineral_type(mineral_name);
        const toml::table& entry = reader.table(node, "[minerals." + mineral_name + "]");
        parse_mineral(entry, mineral_name, minerals[type]);
    }
}

void GameDataParser::parse_mineral(const toml::table& entry, const std::string& mineral_name,
                                   MineralData& mineral) const {
    for (const auto& [key, node]: entry) {
        const std::string field(key.str());
        const std::string context = "minerals." + mineral_name + "." + field;
        if (field == "hits") {
            mineral.hits_required = reader.positive_uint8(node, context);
        } else if (field == "min_room_level") {
            mineral.min_room_level = reader.positive_uint8(node, context);
        } else if (field == "break_chance_percent") {
            mineral.break_chance_percent = reader.percent(node, context);
        } else if (field == "orc_ambush_percent") {
            mineral.orc_ambush_percent = reader.percent(node, context);
        } else if (field == "spawn_weight") {
            mineral.spawn_weight = reader.positive_uint8(node, context);
        } else {
            throw GameConfigParseError("Clave desconocida en [minerals." + mineral_name + "]: '" +
                                       field + "'");
        }
    }
}

ItemType GameDataParser::parse_mineral_type(const std::string& name) const {
    static const std::unordered_map<std::string, ItemType> MINERAL_MAP = {
            {"coal", ItemType::COAL},
            {"lapis", ItemType::LAPIS},
            {"silver", ItemType::SILVER},
            {"gold", ItemType::GOLD},
    };

    const auto it = MINERAL_MAP.find(name);
    if (it == MINERAL_MAP.end()) {
        throw GameConfigParseError("Mineral desconocido en [minerals]: '" + name + "'");
    }
    return it->second;
}

void GameDataParser::parse_crops(const toml::table& root, CropTable& crops) const {
    const toml::table* table = reader.section(root, "crops");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string crop_name(key.str());
        const CropType type = parse_crop_type(crop_name);
        const toml::table& entry = reader.table(node, "[crops." + crop_name + "]");
        parse_crop(entry, crop_name, crops.at(type));
    }
}

void GameDataParser::parse_crop(const toml::table& entry, const std::string& crop_name,
                                CropData& crop) const {
    for (const auto& [key, node]: entry) {
        const std::string field(key.str());
        const std::string context = "crops." + crop_name + "." + field;
        if (field == "waterings_per_day") {
            crop.waterings_per_day = reader.positive_uint8(node, context);
        } else if (field == "days_to_harvest") {
            crop.days_to_harvest = reader.positive_uint8(node, context);
        } else if (field == "regrow_days") {
            crop.regrow_days = reader.uint8(node, context);
        } else if (field == "tolerates_skipped_watering") {
            crop.tolerates_skipped_watering = reader.boolean(node, context);
        } else {
            throw GameConfigParseError("Clave desconocida en [crops." + crop_name + "]: '" + field +
                                       "'");
        }
    }

    // Se valida con la fila completa: el archivo puede cambiar solo una de las
    // dos claves. Al rebrotar, la planta vuelve a days_to_harvest - regrow_days.
    if (crop.regrow_days > crop.days_to_harvest) {
        throw GameConfigParseError("crops." + crop_name +
                                   ".regrow_days no puede ser mayor que days_to_harvest (" +
                                   std::to_string(crop.days_to_harvest) + ")");
    }
}

CropType GameDataParser::parse_crop_type(const std::string& name) const {
    static const std::unordered_map<std::string, CropType> CROP_MAP = {
            {"strawberry", CropType::STRAWBERRY},
            {"green_onion", CropType::GREEN_ONION},
            {"potato", CropType::POTATO},
            {"pumpkin", CropType::PUMPKIN},
    };

    const auto it = CROP_MAP.find(name);
    if (it == CROP_MAP.end()) {
        throw GameConfigParseError("Cultivo desconocido en [crops]: '" + name + "'");
    }
    return it->second;
}

void GameDataParser::parse_animals(const toml::table& root, AnimalTable& animals) const {
    const toml::table* table = reader.section(root, "animals");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string animal_name(key.str());
        const AnimalType type = parse_animal_type(animal_name);
        const toml::table& entry = reader.table(node, "[animals." + animal_name + "]");
        parse_animal(entry, animal_name, animals.at(type));
    }
}

void GameDataParser::parse_animal(const toml::table& entry, const std::string& animal_name,
                                  AnimalData& animal) const {
    for (const auto& [key, node]: entry) {
        const std::string field(key.str());
        const std::string context = "animals." + animal_name + "." + field;
        if (field == "production_interval_days") {
            animal.production_interval_days = reader.positive_uint8(node, context);
        } else if (field == "max_per_farm") {
            animal.max_per_farm = reader.positive_uint8(node, context);
        } else {
            throw GameConfigParseError("Clave desconocida en [animals." + animal_name + "]: '" +
                                       field + "'");
        }
    }
}

AnimalType GameDataParser::parse_animal_type(const std::string& name) const {
    static const std::unordered_map<std::string, AnimalType> ANIMAL_MAP = {
            {"cow", AnimalType::COW},
            {"hen", AnimalType::HEN},
    };

    const auto it = ANIMAL_MAP.find(name);
    if (it == ANIMAL_MAP.end()) {
        throw GameConfigParseError("Animal desconocido en [animals]: '" + name + "'");
    }
    return it->second;
}

void GameDataParser::parse_starting_inventory(const toml::table& root, GameData& data) const {
    const toml::table* table = reader.section(root, "starting_inventory");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        const std::string context = "starting_inventory." + field;
        if (field == "seeds_per_crop") {
            // Hasta una pila: las semillas de cada cultivo ocupan un solo slot.
            const uint8_t seeds = reader.uint8(node, context);
            if (seeds > MAX_UNITS) {
                throw GameConfigParseError(context + " debe ser un entero entre 0 y " +
                                           std::to_string(MAX_UNITS));
            }
            data.starting_seeds_per_crop = seeds;
        } else {
            throw GameConfigParseError("Clave desconocida en [starting_inventory]: '" + field +
                                       "'");
        }
    }
}

void GameDataParser::parse_robin(const toml::table& root, std::vector<ItemType>& catalog) const {
    const toml::table* table = reader.section(root, "robin");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        if (field != "catalog") {
            throw GameConfigParseError("Clave desconocida en [robin]: '" + field + "'");
        }

        const toml::array* items = node.as_array();
        if (items == nullptr || items->empty()) {
            throw GameConfigParseError("robin.catalog debe ser una lista con al menos un producto");
        }

        std::vector<ItemType> parsed;
        std::set<ItemType> seen;
        for (const toml::node& item: *items) {
            const auto name = item.value<std::string>();
            if (!name.has_value()) {
                throw GameConfigParseError("robin.catalog solo puede tener nombres de productos");
            }
            const ItemType type = reader.item_type(*name, "robin.catalog");
            if (!is_robin_product(type)) {
                throw GameConfigParseError("Robin no vende '" + *name + "' (robin.catalog)");
            }
            if (!seen.insert(type).second) {
                throw GameConfigParseError("Producto repetido en robin.catalog: '" + *name + "'");
            }
            parsed.push_back(type);
        }
        catalog = std::move(parsed);
    }
}

bool GameDataParser::is_robin_product(ItemType type) const {
    static const std::set<ItemType> PRODUCTS = {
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
    return PRODUCTS.count(type) != 0;
}
