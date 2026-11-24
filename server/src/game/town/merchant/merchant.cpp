#include "merchant.h"

#include <memory>
#include <string>
#include <utility>

Merchant::Merchant(): market_pricing(std::make_shared<MarketPricing>()) {}

Merchant::Merchant(MarketPricingPtr pricing):
        market_pricing(pricing ? std::move(pricing) : std::make_shared<MarketPricing>()) {}

std::string Merchant::handle_command(Player& player, const std::string& command_name,
                                     const std::string& arguments) {
    return run_command(player, command_name, arguments).message;
}

const MarketPricingPtr& Merchant::pricing() const { return market_pricing; }
