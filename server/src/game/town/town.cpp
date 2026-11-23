#include "town.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <string>

#include "merchant/clint.h"
#include "merchant/marnie.h"
#include "merchant/pierre.h"
#include "merchant/robin.h"

Town::Town(const EconomyConfig& economy, Farm& farm):
        merchants(),
        community_center(),
        pending_market_bonus(false),
        active_market_bonus(false),
        market_pricing(std::make_shared<MarketPricing>()) {
    initialize_merchants(economy, farm);
}

void Town::initialize_merchants(const EconomyConfig& economy, Farm& farm) {
    merchants["pierre"] = std::make_unique<Pierre>(economy, market_pricing);
    merchants["marnie"] = std::make_unique<Marnie>(farm, market_pricing);
    merchants["clint"] = std::make_unique<Clint>(market_pricing);
    merchants["robin"] = std::make_unique<Robin>(economy, market_pricing);
}

void Town::rebind_farm(Farm& farm) {
    merchants["marnie"] = std::make_unique<Marnie>(farm, market_pricing);
}

Merchant* Town::find_merchant(const std::string& merchant_name) {
    const auto iterator = merchants.find(merchant_name);
    if (iterator == merchants.end()) {
        return nullptr;
    }

    return iterator->second.get();
}

CommunityCenter& Town::get_community_center() { return community_center; }

const CommunityCenter& Town::get_community_center() const { return community_center; }

void Town::trigger_next_day_market_bonus() { pending_market_bonus = true; }

bool Town::is_market_bonus_active() const { return active_market_bonus; }

void Town::advance_day() {
    active_market_bonus = pending_market_bonus;
    pending_market_bonus = false;
    market_pricing->set_active(active_market_bonus);
    for (auto& [name, merchant]: merchants) {
        merchant->advance_day();
    }
}

const MarketPricingPtr& Town::get_market_pricing() const { return market_pricing; }
