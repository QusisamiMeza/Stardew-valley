#include "toml_reader.h"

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

const int64_t MAX_PRICE = 100000;
const int64_t MAX_PERCENT = 100;

}  // namespace

toml::table TomlReader::read_file(const std::string& path, const std::string& description) const {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec)) {
        throw GameConfigParseError("Error al leer " + description + " '" + path +
                                   "': no existe o no es un archivo regular");
    }

    try {
        return toml::parse_file(path);
    } catch (const toml::parse_error& err) {
        throw GameConfigParseError("Error al leer " + description + " '" + path +
                                   "': " + std::string(err.description()));
    }
}

const toml::table* TomlReader::section(const toml::table& root, const std::string& name) const {
    const toml::node* node = root.get(name);
    if (node == nullptr) {
        return nullptr;
    }
    return &table(*node, "[" + name + "]");
}

const toml::table& TomlReader::table(const toml::node& node, const std::string& context) const {
    const toml::table* result = node.as_table();
    if (result == nullptr) {
        throw GameConfigParseError(context + " debe ser una tabla");
    }
    return *result;
}

int64_t TomlReader::integer_in_range(const toml::node& node, const std::string& context,
                                     int64_t min, int64_t max) const {
    const auto raw = node.value_exact<int64_t>();
    if (!raw.has_value()) {
        throw GameConfigParseError(context + " debe ser un entero");
    }
    if (*raw < min || *raw > max) {
        throw GameConfigParseError(context + " debe ser un entero entre " + std::to_string(min) +
                                   " y " + std::to_string(max));
    }
    return *raw;
}

uint16_t TomlReader::positive_uint16(const toml::node& node, const std::string& context) const {
    const int64_t max = std::numeric_limits<uint16_t>::max();
    return static_cast<uint16_t>(integer_in_range(node, context, 1, max));
}

uint16_t TomlReader::uint16(const toml::node& node, const std::string& context) const {
    const int64_t max = std::numeric_limits<uint16_t>::max();
    return static_cast<uint16_t>(integer_in_range(node, context, 0, max));
}

uint8_t TomlReader::positive_uint8(const toml::node& node, const std::string& context) const {
    const int64_t max = std::numeric_limits<uint8_t>::max();
    return static_cast<uint8_t>(integer_in_range(node, context, 1, max));
}

uint8_t TomlReader::uint8(const toml::node& node, const std::string& context) const {
    const int64_t max = std::numeric_limits<uint8_t>::max();
    return static_cast<uint8_t>(integer_in_range(node, context, 0, max));
}

bool TomlReader::boolean(const toml::node& node, const std::string& context) const {
    const auto raw = node.value_exact<bool>();
    if (!raw.has_value()) {
        throw GameConfigParseError(context + " debe ser true o false");
    }
    return *raw;
}

uint8_t TomlReader::percent(const toml::node& node, const std::string& context) const {
    return static_cast<uint8_t>(integer_in_range(node, context, 0, MAX_PERCENT));
}

float TomlReader::positive_float(const toml::node& node, const std::string& context,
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

uint32_t TomlReader::price(const toml::node& node, const std::string& context) const {
    return static_cast<uint32_t>(integer_in_range(node, context, 0, MAX_PRICE));
}

ItemType TomlReader::item_type(const std::string& name, const std::string& context) const {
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
        throw GameConfigParseError("Producto desconocido en " + context + ": '" + name + "'");
    }
    return it->second;
}
