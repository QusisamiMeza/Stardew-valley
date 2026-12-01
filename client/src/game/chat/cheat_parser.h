#ifndef CHEAT_PARSER_H
#define CHEAT_PARSER_H

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "messages/cheat.h"

class CheatParser {
public:
    CheatParser();

    // Arma el cheat si el texto empieza con !, nullopt si no es un cheat valido
    std::optional<Cheat> parse(const std::string& raw) const;

private:
    struct Entry {
        CheatType type;
        std::optional<int32_t> default_value;
    };

    std::map<std::string, Entry> entries;
};

#endif  // CHEAT_PARSER_H
