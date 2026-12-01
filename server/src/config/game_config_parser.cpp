#include "game_config_parser.h"

#include <cmath>
#include <filesystem>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>
#include <unordered_map>

GameConfigParseError::GameConfigParseError(const std::string& message):
        std::runtime_error(message) {}

namespace {

const uint32_t MAX_PRICE = 100000;
const double MAX_TRAP_SECONDS = 65.0;

}  // namespace

GameConfig GameConfigParser::load(const std::string& path) const {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        throw GameConfigParseError("Error al leer configuracion '" + path +
                                   "': no existe o no es un archivo regular");
    }

    try {
        const toml::table root = toml::parse_file(path);
        return parse_table(root);
    } catch (const toml::parse_error& err) {
        throw GameConfigParseError("Error al leer configuracion '" + path +
                                   "': " + std::string(err.description()));
    } catch (const GameConfigParseError& err) {
        throw GameConfigParseError("Error en configuracion '" + path + "': " + err.what());
    }
}

GameConfig GameConfigParser::parse(const std::string& toml_content) const {
    try {
        const toml::table root = toml::parse(toml_content);
        return parse_table(root);
    } catch (const toml::parse_error& err) {
        throw GameConfigParseError("Error al parsear configuracion TOML: " +
                                   std::string(err.description()));
    }
}

GameConfig GameConfigParser::parse_table(const toml::table& root) const {
    for (const auto& [key, node]: root) {
        const std::string section(key.str());
        if (section != "session" && section != "time" && section != "player" &&
            section != "enemies" && section != "traps" && section != "prices" &&
            section != "animals") {
            throw GameConfigParseError("Seccion desconocida en configuracion: [" + section + "]");
        }
    }

    GameConfig config;
    parse_session(root, config.session);
    parse_time(root, config.time);
    parse_player(root, config.player);
    parse_enemies(root, config.combat);
    parse_traps(root, config.combat);
    parse_prices(root, config.economy);
    parse_animals(root, config.economy);
    return config;
}

void GameConfigParser::parse_session(const toml::table& root, SessionConfig& session) const {
    const toml::node* section = root.get("session");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[session] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        if (field == "max_players") {
            session.max_players = parse_positive_uint16(node, "session.max_players");
        } else {
            throw GameConfigParseError("Clave desconocida en [session]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_time(const toml::table& root, TimeConfig& time) const {
    const toml::node* section = root.get("time");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[time] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        if (field == "day_speed") {
            const auto speed_str = node.value<std::string>();
            if (!speed_str.has_value()) {
                throw GameConfigParseError("time.day_speed debe ser un string");
            }
            time.day_speed = parse_day_speed(*speed_str);
        } else {
            throw GameConfigParseError("Clave desconocida en [time]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_player(const toml::table& root, PlayerConfig& player) const {
    const toml::node* section = root.get("player");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[player] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        if (field == "life") {
            player.life = parse_positive_uint16(node, "player.life");
        } else if (field == "energy") {
            player.energy = parse_positive_uint16(node, "player.energy");
        } else if (field == "sword_damage") {
            player.sword_damage = parse_positive_uint16(node, "player.sword_damage");
        } else if (field == "speed") {
            player.speed = parse_positive_float(node, "player.speed", MAX_MOVE_SPEED);
        } else if (field == "tool_energy_cost") {
            player.tool_energy_cost = parse_uint16(node, "player.tool_energy_cost");
        } else if (field == "animal_energy_cost") {
            player.animal_energy_cost = parse_uint16(node, "player.animal_energy_cost");
        } else if (field == "merchant_energy_cost") {
            player.merchant_energy_cost = parse_uint16(node, "player.merchant_energy_cost");
        } else {
            throw GameConfigParseError("Clave desconocida en [player]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_enemies(const toml::table& root, CombatConfig& combat) const {
    const toml::node* section = root.get("enemies");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[enemies] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string enemy_name(key.str());
        const EnemyType enemy_type = parse_enemy_type(enemy_name);
        const toml::table* enemy_table = node.as_table();
        if (enemy_table == nullptr) {
            throw GameConfigParseError("[enemies." + enemy_name + "] debe ser una tabla");
        }

        EnemyConfig& stats = combat.enemies[enemy_type];
        for (const auto& [field_key, field_node]: *enemy_table) {
            const std::string field(field_key.str());
            const std::string context = "enemies." + enemy_name + "." + field;
            if (field == "life") {
                stats.life = parse_positive_uint16(field_node, context);
            } else if (field == "damage") {
                stats.damage = parse_positive_uint16(field_node, context);
            } else if (field == "speed") {
                stats.speed = parse_positive_float(field_node, context, MAX_MOVE_SPEED);
            } else {
                throw GameConfigParseError("Clave desconocida en [enemies." + enemy_name + "]: '" +
                                           field + "'");
            }
        }
    }
}

void GameConfigParser::parse_traps(const toml::table& root, CombatConfig& combat) const {
    const toml::node* section = root.get("traps");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[traps] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        const std::string context = "traps." + field;
        if (field == "damage") {
            combat.trap_damage = parse_positive_uint16(node, context);
        } else if (field == "active_duration") {
            combat.trap_active_duration = parse_positive_float(node, context, MAX_TRAP_SECONDS);
        } else if (field == "inactive_duration") {
            combat.trap_inactive_duration = parse_positive_float(node, context, MAX_TRAP_SECONDS);
        } else if (field == "damage_interval") {
            combat.trap_damage_interval = parse_positive_float(node, context, MAX_TRAP_SECONDS);
        } else {
            throw GameConfigParseError("Clave desconocida en [traps]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_prices(const toml::table& root, EconomyConfig& economy) const {
    const toml::node* section = root.get("prices");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[prices] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string item_name(key.str());
        const ItemType item_type = parse_item_type(item_name);
        const toml::table* entry = node.as_table();
        if (entry == nullptr) {
            throw GameConfigParseError("[prices." + item_name + "] debe ser una tabla");
        }

        parse_price_entry(*entry, "prices." + item_name, economy.prices[item_type]);
    }
}

void GameConfigParser::parse_animals(const toml::table& root, EconomyConfig& economy) const {
    const toml::node* section = root.get("animals");
    if (section == nullptr) {
        return;
    }

    const toml::table* table = section->as_table();
    if (table == nullptr) {
        throw GameConfigParseError("[animals] debe ser una tabla");
    }

    for (const auto& [key, node]: *table) {
        const std::string animal_name(key.str());
        const AnimalType animal_type = parse_animal_type(animal_name);
        const toml::table* entry = node.as_table();
        if (entry == nullptr) {
            throw GameConfigParseError("[animals." + animal_name + "] debe ser una tabla");
        }

        parse_price_entry(*entry, "animals." + animal_name, economy.animal_prices[animal_type]);
    }
}

void GameConfigParser::parse_price_entry(const toml::table& entry, const std::string& context,
                                         ItemPrices& target) const {
    for (const auto& [key, node]: entry) {
        const std::string field(key.str());
        if (field == "buy") {
            target.buy = parse_price(node, context + ".buy");
        } else if (field == "sell") {
            target.sell = parse_price(node, context + ".sell");
        } else {
            throw GameConfigParseError("Clave desconocida en [" + context + "]: '" + field + "'");
        }
    }
}

uint16_t GameConfigParser::parse_positive_uint16(const toml::node& node,
                                                 const std::string& context) const {
    const auto raw = node.value_exact<int64_t>();
    if (!raw.has_value()) {
        throw GameConfigParseError(context + " debe ser un entero");
    }
    if (*raw <= 0 || *raw > static_cast<int64_t>(std::numeric_limits<uint16_t>::max())) {
        throw GameConfigParseError(context + " debe ser un entero positivo dentro de uint16");
    }
    return static_cast<uint16_t>(*raw);
}

uint16_t GameConfigParser::parse_uint16(const toml::node& node, const std::string& context) const {
    const auto raw = node.value_exact<int64_t>();
    if (!raw.has_value()) {
        throw GameConfigParseError(context + " debe ser un entero");
    }
    if (*raw < 0 || *raw > static_cast<int64_t>(std::numeric_limits<uint16_t>::max())) {
        throw GameConfigParseError(context + " debe ser un entero no negativo dentro de uint16");
    }
    return static_cast<uint16_t>(*raw);
}

float GameConfigParser::parse_positive_float(const toml::node& node, const std::string& context,
                                             double max) const {
    // value<double> acepta tanto 2.5 como 2.
    const auto raw = node.value<double>();
    if (!raw.has_value()) {
        throw GameConfigParseError(context + " debe ser un numero");
    }
    // TOML admite inf y nan: se descartan junto con los no positivos.
    if (!std::isfinite(*raw) || *raw <= 0.0 || *raw > max) {
        std::ostringstream limit;
        limit << max;
        throw GameConfigParseError(context + " debe ser un numero mayor que 0 y hasta " +
                                   limit.str());
    }
    return static_cast<float>(*raw);
}

uint32_t GameConfigParser::parse_price(const toml::node& node, const std::string& context) const {
    const auto raw = node.value_exact<int64_t>();
    if (!raw.has_value()) {
        throw GameConfigParseError(context + " debe ser un entero");
    }
    if (*raw < 0 || *raw > static_cast<int64_t>(MAX_PRICE)) {
        throw GameConfigParseError(context + " debe ser un entero entre 0 y " +
                                   std::to_string(MAX_PRICE));
    }
    return static_cast<uint32_t>(*raw);
}

DaySpeed GameConfigParser::parse_day_speed(const std::string& value) const {
    if (value == "slow") {
        return DaySpeed::SLOW;
    }
    if (value == "medium") {
        return DaySpeed::MEDIUM;
    }
    if (value == "fast") {
        return DaySpeed::FAST;
    }

    throw GameConfigParseError("Valor invalido para time.day_speed: '" + value +
                               "' (esperado: slow, medium o fast)");
}

EnemyType GameConfigParser::parse_enemy_type(const std::string& name) const {
    static const std::unordered_map<std::string, EnemyType> ENEMY_MAP = {
            {"skeleton", EnemyType::SKELETON},
            {"orc", EnemyType::ORC},
            {"male_vampire", EnemyType::MALE_VAMPIRE},
            {"female_vampire", EnemyType::FEMALE_VAMPIRE},
            {"skull", EnemyType::SKULL},
    };

    const auto it = ENEMY_MAP.find(name);
    if (it == ENEMY_MAP.end()) {
        throw GameConfigParseError("Tipo de enemigo desconocido en [enemies]: '" + name + "'");
    }
    return it->second;
}

ItemType GameConfigParser::parse_item_type(const std::string& name) const {
    static const std::unordered_map<std::string, ItemType> ITEM_MAP = {
            // Semillas
            {"strawberry_seed", ItemType::STRAWBERRY_SEED},
            {"green_onion_seed", ItemType::GREEN_ONION_SEED},
            {"potato_seed", ItemType::POTATO_SEED},
            {"pumpkin_seed", ItemType::PUMPKIN_SEED},
            // Cultivos y productos animales
            {"strawberry", ItemType::STRAWBERRY},
            {"green_onion", ItemType::GREEN_ONION},
            {"potato", ItemType::POTATO},
            {"pumpkin", ItemType::PUMPKIN},
            {"milk", ItemType::MILK},
            {"egg", ItemType::EGG},
            // Minerales
            {"coal", ItemType::COAL},
            {"lapis", ItemType::LAPIS},
            {"silver", ItemType::SILVER},
            {"gold", ItemType::GOLD},
            // Cofre y decoraciones
            {"chest", ItemType::CHEST},
            {"furniture_table", ItemType::FURNITURE_TABLE},
            {"furniture_chair", ItemType::FURNITURE_CHAIR},
            {"furniture_lamp", ItemType::FURNITURE_LAMP},
            {"furniture_rug", ItemType::FURNITURE_RUG},
            {"furniture_plant", ItemType::FURNITURE_PLANT},
            {"furniture_painting", ItemType::FURNITURE_PAINTING},
            {"furniture_vase", ItemType::FURNITURE_VASE},
            {"furniture_box", ItemType::FURNITURE_BOX},
            {"furniture_sign", ItemType::FURNITURE_SIGN},
            {"furniture_small_bench", ItemType::FURNITURE_SMALL_BENCH},
            {"furniture_decoration", ItemType::FURNITURE_DECORATION},
            {"furniture_shrub", ItemType::FURNITURE_SHRUB},
            {"furniture_statue", ItemType::FURNITURE_STATUE},
    };

    const auto it = ITEM_MAP.find(name);
    if (it == ITEM_MAP.end()) {
        throw GameConfigParseError("Producto desconocido en [prices]: '" + name + "'");
    }
    return it->second;
}

AnimalType GameConfigParser::parse_animal_type(const std::string& name) const {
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
