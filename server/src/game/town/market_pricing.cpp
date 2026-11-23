#include "market_pricing.h"

MarketPricing::MarketPricing(): active(false) {}

void MarketPricing::set_active(bool is_active) { active = is_active; }

bool MarketPricing::is_active() const { return active; }

uint32_t MarketPricing::buy_price(uint32_t base) const {
    if (active) {
        return base / 2;
    }
    return base;
}

uint32_t MarketPricing::sell_price(uint32_t base) const {
    if (active) {
        return base * 2;
    }
    return base;
}
