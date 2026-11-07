#include "town.h"

#include <algorithm>
#include <cctype>
#include <memory>

#include "merchant/pierre.h"

Town::Town(const EconomyConfig& economy): merchants() { initialize_merchants(economy); }

void Town::initialize_merchants(const EconomyConfig& economy) {
    merchants["pierre"] = std::make_unique<Pierre>(economy);
}

Merchant* Town::find_merchant(const std::string &merchant_name) {
    const auto iterator = merchants.find(merchant_name);
    if (iterator == merchants.end()) {
        return nullptr;
    }

    return iterator->second.get();
}
