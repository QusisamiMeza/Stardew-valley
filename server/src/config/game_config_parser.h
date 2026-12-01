#ifndef GAME_CONFIG_PARSER_H
#define GAME_CONFIG_PARSER_H

#include <string>

#include <toml++/toml.hpp>

#include "../game_config.h"

#include "toml_reader.h"

// Parser de configuración del servidor en formato TOML.
// Todas las secciones y claves son opcionales: lo que no esté presente conserva
// los valores por defecto de GameConfig.
class GameConfigParser {
public:
    GameConfigParser() = default;

    // Carga y valida la configuración desde un archivo .toml.
    GameConfig load(const std::string& path) const;

    // Parsea y valida la configuración desde un string TOML.
    GameConfig parse(const std::string& toml_content) const;

    GameConfigParser(const GameConfigParser&) = delete;
    GameConfigParser& operator=(const GameConfigParser&) = delete;

private:
    TomlReader reader;

    GameConfig parse_table(const toml::table& root) const;

    void parse_session(const toml::table& root, SessionConfig& session) const;
    void parse_time(const toml::table& root, TimeConfig& time) const;
    void parse_player(const toml::table& root, PlayerConfig& player) const;
    void parse_enemies(const toml::table& root, CombatConfig& combat) const;
    void parse_traps(const toml::table& root, CombatConfig& combat) const;
    void parse_prices(const toml::table& root, EconomyConfig& economy) const;
    void parse_animals(const toml::table& root, EconomyConfig& economy) const;

    DaySpeed parse_day_speed(const std::string& value) const;
    EnemyType parse_enemy_type(const std::string& name) const;
    AnimalType parse_animal_type(const std::string& name) const;
    void parse_price_entry(const toml::table& entry, const std::string& context,
                           ItemPrices& target) const;
};

#endif  // GAME_CONFIG_PARSER_H
