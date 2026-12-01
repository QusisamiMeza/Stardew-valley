#include "cheat_parser.h"

#include <charconv>
#include <sstream>

namespace {
constexpr char CHEAT_PREFIX = '!';

std::optional<int32_t> parse_number(const std::string& text) {
    int32_t value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc() || ptr != end) {
        return std::nullopt;
    }
    return value;
}
}  // namespace

CheatParser::CheatParser() {
    entries["vida"] = {CheatType::SET_HEALTH, std::nullopt};
    entries["energia"] = {CheatType::SET_ENERGY, std::nullopt};
    entries["oro"] = {CheatType::ADD_GOLD, std::nullopt};
    entries["bundle"] = {CheatType::COMPLETE_BUNDLE, std::nullopt};
    entries["bundles"] = {CheatType::COMPLETE_ALL_BUNDLES, 0};
    entries["nivel"] = {CheatType::ADVANCE_DUNGEON_LEVEL, 1};
    entries["regar"] = {CheatType::WATER_ALL_CROPS, 0};
    entries["alimentar"] = {CheatType::FEED_ALL_ANIMALS, 0};
    entries["tiempo"] = {CheatType::ADVANCE_DAY, 1};
}

std::optional<Cheat> CheatParser::parse(const std::string& raw) const {
    const std::size_t first = raw.find_first_not_of(" \t");
    if (first == std::string::npos || raw[first] != CHEAT_PREFIX) {
        return std::nullopt;
    }

    std::istringstream stream(raw.substr(first + 1));
    std::string name;
    std::string number;
    stream >> name >> number;

    const auto entry = entries.find(name);
    if (entry == entries.end()) {
        return std::nullopt;
    }

    if (number.empty()) {
        if (!entry->second.default_value) {
            return std::nullopt;
        }
        return Cheat{entry->second.type, *entry->second.default_value};
    }

    const std::optional<int32_t> value = parse_number(number);
    if (!value) {
        return std::nullopt;
    }
    return Cheat{entry->second.type, *value};
}
