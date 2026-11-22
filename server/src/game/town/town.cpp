#include "town.h"

#include <algorithm>
#include <cctype>
#include <memory>

#include "merchant/clint.h"
#include "merchant/marnie.h"
#include "merchant/pierre.h"
#include "merchant/robin.h"

Town::Town(const EconomyConfig& economy, Farm& farm):
        merchants(), community_center(), pending_market_bonus(false), active_market_bonus(false) {
    initialize_merchants(economy, farm);
}

void Town::initialize_merchants(const EconomyConfig& economy, Farm& farm) {
    merchants["pierre"] = std::make_unique<Pierre>(economy);
    merchants["marnie"] = std::make_unique<Marnie>(farm);
    merchants["clint"] = std::make_unique<Clint>();
    merchants["robin"] = std::make_unique<Robin>(economy);
}

void Town::rebind_farm(Farm& farm) {
    merchants["marnie"] = std::make_unique<Marnie>(farm);
    merchants["marnie"]->set_market_bonus(active_market_bonus);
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
    for (auto& [name, merchant]: merchants) {
        if (merchant != nullptr) {
            merchant->set_market_bonus(active_market_bonus);
            merchant->advance_day();
        }
    }
}
