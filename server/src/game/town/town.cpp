#include "town.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <string>
#include <vector>

#include "merchant/clint.h"
#include "merchant/marnie.h"
#include "merchant/pierre.h"
#include "merchant/robin.h"

Town::Town(const EconomyConfig& economy, Farm& farm):
        economy(economy),
        merchants(),
        community_center(),
        pending_market_bonus(false),
        active_market_bonus(false),
        market_pricing(std::make_shared<MarketPricing>()) {
    initialize_merchants(farm);
}

void Town::initialize_merchants(Farm& farm) {
    merchants["pierre"] = std::make_unique<Pierre>(economy, market_pricing);
    merchants["marnie"] = std::make_unique<Marnie>(farm, economy, market_pricing);
    merchants["clint"] = std::make_unique<Clint>(economy, market_pricing);
    merchants["robin"] = std::make_unique<Robin>(economy, market_pricing);
}

void Town::rebind_farm(Farm& farm) {
    merchants["marnie"] = std::make_unique<Marnie>(farm, economy, market_pricing);
}

Merchant* Town::find_merchant(const std::string& merchant_name) {
    const auto iterator = merchants.find(merchant_name);
    if (iterator == merchants.end()) {
        return nullptr;
    }

    return iterator->second.get();
}

const Merchant* Town::find_merchant(const std::string& merchant_name) const {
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

bool Town::is_market_bonus_pending() const { return pending_market_bonus; }

void Town::set_market_bonus_state(bool active, bool pending) {
    active_market_bonus = active;
    pending_market_bonus = pending;
    market_pricing->set_active(active);
}

uint8_t Town::robin_page() const {
    const auto* robin = dynamic_cast<const Robin*>(find_merchant("robin"));
    return robin ? robin->page() : 0;
}

void Town::set_robin_page(uint8_t new_page) {
    auto* robin = dynamic_cast<Robin*>(find_merchant("robin"));
    if (robin) {
        robin->set_page(new_page);
    }
}

void Town::advance_day() {
    active_market_bonus = pending_market_bonus;
    pending_market_bonus = false;
    market_pricing->set_active(active_market_bonus);
    for (auto& [name, merchant]: merchants) {
        merchant->advance_day();
    }
}

std::vector<BundleSave> Town::save_bundles() const { return community_center.save_bundles(); }

void Town::restore_bundles(const std::vector<BundleSave>& bundles) {
    community_center.restore_bundles(bundles);
}

const MarketPricingPtr& Town::get_market_pricing() const { return market_pricing; }

const EconomyConfig& Town::get_economy() const { return economy; }
