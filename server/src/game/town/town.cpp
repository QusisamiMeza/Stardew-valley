#include "town.h"

#include <algorithm>
#include <cctype>
#include <memory>

#include "merchant/clint.h"
#include "merchant/marnie.h"
#include "merchant/pierre.h"

Town::Town(const EconomyConfig& economy, Farm& farm): merchants() {
    initialize_merchants(economy, farm);
}

void Town::initialize_merchants(const EconomyConfig& economy, Farm& farm) {
    merchants["pierre"] = std::make_unique<Pierre>(economy);
    merchants["marnie"] = std::make_unique<Marnie>(farm);
    merchants["clint"] = std::make_unique<Clint>();
}

void Town::rebind_farm(Farm& farm) { merchants["marnie"] = std::make_unique<Marnie>(farm); }

Merchant* Town::find_merchant(const std::string& merchant_name) {
    const auto iterator = merchants.find(merchant_name);
    if (iterator == merchants.end()) {
        return nullptr;
    }

    return iterator->second.get();
}
