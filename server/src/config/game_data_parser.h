#ifndef GAME_DATA_PARSER_H
#define GAME_DATA_PARSER_H

#include <string>
#include <vector>

#include <toml++/toml.hpp>

#include "game_data.h"
#include "toml_reader.h"

// Parser de los datos del juego (game_data.toml): como se comporta cada tipo
// de mineral, cultivo y animal, el inventario inicial y el catalogo de Robin.
// Igual que la configuracion, todo es opcional: lo que falta conserva los
// valores por defecto de GameData, y una seccion, tipo o clave desconocidos,
// o un valor fuera de rango, son un error.
class GameDataParser {
public:
    GameDataParser() = default;

    // Carga y valida los datos desde un archivo .toml.
    GameData load(const std::string& path) const;

    // Parsea y valida los datos desde un string TOML.
    GameData parse(const std::string& toml_content) const;

    GameDataParser(const GameDataParser&) = delete;
    GameDataParser& operator=(const GameDataParser&) = delete;

private:
    TomlReader reader;

    GameData parse_table(const toml::table& root) const;
    void parse_minerals(const toml::table& root, MineralTable& minerals) const;
    void parse_mineral(const toml::table& entry, const std::string& mineral_name,
                       MineralData& mineral) const;
    ItemType parse_mineral_type(const std::string& name) const;

    void parse_crops(const toml::table& root, CropTable& crops) const;
    void parse_crop(const toml::table& entry, const std::string& crop_name, CropData& crop) const;
    CropType parse_crop_type(const std::string& name) const;

    void parse_animals(const toml::table& root, AnimalTable& animals) const;
    void parse_animal(const toml::table& entry, const std::string& animal_name,
                      AnimalData& animal) const;
    AnimalType parse_animal_type(const std::string& name) const;

    void parse_starting_inventory(const toml::table& root, GameData& data) const;
    void parse_robin(const toml::table& root, std::vector<ItemType>& catalog) const;
    // Lo que Robin puede vender: el cofre y los muebles.
    bool is_robin_product(ItemType type) const;
};

#endif  // GAME_DATA_PARSER_H
