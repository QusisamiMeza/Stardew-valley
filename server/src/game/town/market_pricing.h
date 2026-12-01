#ifndef MARKET_PRICING_H
#define MARKET_PRICING_H

#include <cstdint>
#include <memory>

class MarketPricing {
public:
    MarketPricing();

    void set_active(bool is_active);
    bool is_active() const;

    // 50% de descuento cuando el bonus esta activo (redondeo hacia abajo: base / 2)
    uint32_t buy_price(uint32_t base) const;

    // Doble de precio cuando el bonus esta activo (base * 2)
    uint32_t sell_price(uint32_t base) const;

private:
    bool active;
};

using MarketPricingPtr = std::shared_ptr<MarketPricing>;

#endif  // MARKET_PRICING_H
