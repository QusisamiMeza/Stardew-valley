#ifndef TOWN_H
#define TOWN_H

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../config/economy_config.h"
#include "../../config/game_data.h"
#include "merchant/merchant.h"

#include "community_center.h"

class Farm;

class Town {
public:
    // De `data` salen los minerales que compra Clint y el catalogo de Robin.
    Town(const EconomyConfig& economy, const GameData& data, Farm& farm);
    // Busca un NPC por su nombre
    Merchant* find_merchant(const std::string& merchant_name);
    const Merchant* find_merchant(const std::string& merchant_name) const;

    CommunityCenter& get_community_center();
    const CommunityCenter& get_community_center() const;

    void trigger_next_day_market_bonus();
    bool is_market_bonus_active() const;
    bool is_market_bonus_pending() const;
    void set_market_bonus_state(bool active, bool pending);
    void advance_day();

    std::vector<BundleSave> save_bundles() const;
    void restore_bundles(const std::vector<BundleSave>& bundles);

    uint8_t robin_page() const;
    void set_robin_page(uint8_t new_page);

    const MarketPricingPtr& get_market_pricing() const;
    const EconomyConfig& get_economy() const;

    Town(const Town&) = delete;
    Town& operator=(Town&) = delete;
    Town(Town&&) = default;
    Town& operator=(Town&&) = default;

private:
    EconomyConfig economy;
    std::unordered_map<std::string, std::unique_ptr<Merchant>> merchants;
    CommunityCenter community_center;
    bool pending_market_bonus = false;
    bool active_market_bonus = false;
    MarketPricingPtr market_pricing;

    void initialize_merchants(const GameData& data, Farm& farm);
};

#endif  // TOWN_H
