#include "merchant.h"

#include <memory>
#include <utility>

Merchant::Merchant(): market_pricing(std::make_shared<MarketPricing>()) {}

Merchant::Merchant(MarketPricingPtr pricing):
        market_pricing(pricing ? std::move(pricing) : std::make_shared<MarketPricing>()) {}

const MarketPricingPtr& Merchant::pricing() const { return market_pricing; }
