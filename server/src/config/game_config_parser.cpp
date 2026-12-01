#include "game_config_parser.h"

#include <string>
#include <unordered_map>

namespace {

const double MAX_TRAP_SECONDS = 65.0;

}  // namespace

GameConfig GameConfigParser::load(const std::string& path) const {
    const toml::table root = reader.read_file(path, "configuracion");
    try {
        return parse_table(root);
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
    const toml::table* table = reader.section(root, "session");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        if (field == "max_players") {
            session.max_players = reader.positive_uint16(node, "session.max_players");
        } else {
            throw GameConfigParseError("Clave desconocida en [session]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_time(const toml::table& root, TimeConfig& time) const {
    const toml::table* table = reader.section(root, "time");
    if (table == nullptr) {
        return;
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
    const toml::table* table = reader.section(root, "player");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        if (field == "life") {
            player.life = reader.positive_uint16(node, "player.life");
        } else if (field == "energy") {
            player.energy = reader.positive_uint16(node, "player.energy");
        } else if (field == "sword_damage") {
            player.sword_damage = reader.positive_uint16(node, "player.sword_damage");
        } else if (field == "speed") {
            player.speed = reader.positive_float(node, "player.speed", MAX_MOVE_SPEED);
        } else if (field == "tool_energy_cost") {
            player.tool_energy_cost = reader.uint16(node, "player.tool_energy_cost");
        } else if (field == "animal_energy_cost") {
            player.animal_energy_cost = reader.uint16(node, "player.animal_energy_cost");
        } else if (field == "merchant_energy_cost") {
            player.merchant_energy_cost = reader.uint16(node, "player.merchant_energy_cost");
        } else {
            throw GameConfigParseError("Clave desconocida en [player]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_enemies(const toml::table& root, CombatConfig& combat) const {
    const toml::table* table = reader.section(root, "enemies");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string enemy_name(key.str());
        const EnemyType enemy_type = parse_enemy_type(enemy_name);
        const toml::table& enemy_table = reader.table(node, "[enemies." + enemy_name + "]");

        EnemyConfig& stats = combat.enemies[enemy_type];
        for (const auto& [field_key, field_node]: enemy_table) {
            const std::string field(field_key.str());
            const std::string context = "enemies." + enemy_name + "." + field;
            if (field == "life") {
                stats.life = reader.positive_uint16(field_node, context);
            } else if (field == "damage") {
                stats.damage = reader.positive_uint16(field_node, context);
            } else if (field == "speed") {
                stats.speed = reader.positive_float(field_node, context, MAX_MOVE_SPEED);
            } else {
                throw GameConfigParseError("Clave desconocida en [enemies." + enemy_name + "]: '" +
                                           field + "'");
            }
        }
    }
}

void GameConfigParser::parse_traps(const toml::table& root, CombatConfig& combat) const {
    const toml::table* table = reader.section(root, "traps");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string field(key.str());
        const std::string context = "traps." + field;
        if (field == "damage") {
            combat.trap_damage = reader.positive_uint16(node, context);
        } else if (field == "active_duration") {
            combat.trap_active_duration = reader.positive_float(node, context, MAX_TRAP_SECONDS);
        } else if (field == "inactive_duration") {
            combat.trap_inactive_duration = reader.positive_float(node, context, MAX_TRAP_SECONDS);
        } else if (field == "damage_interval") {
            combat.trap_damage_interval = reader.positive_float(node, context, MAX_TRAP_SECONDS);
        } else {
            throw GameConfigParseError("Clave desconocida en [traps]: '" + field + "'");
        }
    }
}

void GameConfigParser::parse_prices(const toml::table& root, EconomyConfig& economy) const {
    const toml::table* table = reader.section(root, "prices");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string item_name(key.str());
        const ItemType item_type = reader.item_type(item_name, "[prices]");
        const toml::table& entry = reader.table(node, "[prices." + item_name + "]");
        parse_price_entry(entry, "prices." + item_name, economy.prices[item_type]);
    }
}

void GameConfigParser::parse_animals(const toml::table& root, EconomyConfig& economy) const {
    const toml::table* table = reader.section(root, "animals");
    if (table == nullptr) {
        return;
    }

    for (const auto& [key, node]: *table) {
        const std::string animal_name(key.str());
        const AnimalType animal_type = parse_animal_type(animal_name);
        const toml::table& entry = reader.table(node, "[animals." + animal_name + "]");
        parse_price_entry(entry, "animals." + animal_name, economy.animal_prices[animal_type]);
    }
}

void GameConfigParser::parse_price_entry(const toml::table& entry, const std::string& context,
                                         ItemPrices& target) const {
    for (const auto& [key, node]: entry) {
        const std::string field(key.str());
        if (field == "buy") {
            target.buy = reader.price(node, context + ".buy");
        } else if (field == "sell") {
            target.sell = reader.price(node, context + ".sell");
        } else {
            throw GameConfigParseError("Clave desconocida en [" + context + "]: '" + field + "'");
        }
    }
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
