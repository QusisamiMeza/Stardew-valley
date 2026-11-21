#include "quality.h"

#include <algorithm>
#include <array>

namespace {

struct Threshold {
    uint16_t max_debt;
    Quality level;
};

// Deuda maxima que tolera cada nivel, de mejor a peor
const std::array<Threshold, 4> THRESHOLDS = {{
        {0, Quality::AMAZING},
        {1, Quality::EXCELLENT},
        {3, Quality::GOOD},
        {UINT16_MAX, Quality::BASE},
}};

const std::array<const char*, quality::LEVEL_COUNT> NAMES = {
        {"base", "buena", "excelente", "increible", "perfecta"}};

}  // namespace

namespace quality {

std::size_t index_of(Quality level) {
    const auto raw = static_cast<std::size_t>(level);
    return raw < LEVEL_COUNT ? raw : 0;
}

const char* name_of(Quality level) { return NAMES[index_of(level)]; }

std::optional<Quality> from_name(const std::string& name) {
    if (name == "base") {
        return Quality::BASE;
    }
    if (name == "buena" || name == "bueno") {
        return Quality::GOOD;
    }
    if (name == "excelente") {
        return Quality::EXCELLENT;
    }
    if (name == "increible") {
        return Quality::AMAZING;
    }
    if (name == "perfecta" || name == "perfecto") {
        return Quality::PERFECT;
    }
    return std::nullopt;
}

uint32_t price_for(uint32_t base_price, Quality level) {
    const uint64_t base = static_cast<uint64_t>(base_price);
    switch (level) {
        case Quality::BASE:
            return base_price;
        case Quality::GOOD:
            return static_cast<uint32_t>((base * 5 + 2) / 4);
        case Quality::EXCELLENT:
            return static_cast<uint32_t>(base * 2);
        case Quality::AMAZING:
            return static_cast<uint32_t>(base * 4);
        case Quality::PERFECT:
            return static_cast<uint32_t>(base * 8);
    }
    return base_price;
}

Quality next_level(Quality level) {
    const std::size_t raw = index_of(level);
    return raw + 1 < LEVEL_COUNT ? static_cast<Quality>(raw + 1) : Quality::PERFECT;
}

uint16_t debt_of(uint8_t late_waterings, uint8_t days_ready) {
    const unsigned total =
            static_cast<unsigned>(late_waterings) + static_cast<unsigned>(days_ready);
    return total > UINT16_MAX ? UINT16_MAX : static_cast<uint16_t>(total);
}

bool is_lucky(uint8_t luck_roll) { return luck_roll < LUCK_CHANCE; }

Quality from_debt(uint16_t debt, uint8_t luck_roll) {
    const auto it = std::find_if(THRESHOLDS.begin(), THRESHOLDS.end(),
                                 [debt](const Threshold& t) { return debt <= t.max_debt; });
    const Quality earned = it == THRESHOLDS.end() ? Quality::BASE : it->level;
    return is_lucky(luck_roll) ? next_level(earned) : earned;
}

}  // namespace quality
