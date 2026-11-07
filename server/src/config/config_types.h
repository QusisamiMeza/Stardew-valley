#ifndef CONFIG_TYPES_H
#define CONFIG_TYPES_H

#include <cstdint>

enum class DaySpeed : uint8_t { SLOW = 0, MEDIUM, FAST };

struct EnemyConfig {
    uint16_t life = 1;
    uint16_t damage = 1;
};

struct ItemPrices {
    uint32_t buy = 0;
    uint32_t sell = 0;
};

#endif  // CONFIG_TYPES_H
