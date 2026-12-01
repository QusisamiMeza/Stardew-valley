#ifndef MARNIE_H
#define MARNIE_H

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

#include "../../../config/economy_config.h"
#include "../../farm/farm.h"
#include "../../player.h"

#include "merchant.h"

class Marnie: public Merchant {
public:
    explicit Marnie(Farm& farm, MarketPricingPtr pricing = nullptr);
    Marnie(Farm& farm, const EconomyConfig& economy, MarketPricingPtr pricing = nullptr);

    const std::string& get_name() const override;

    std::string greeting() const override;

    MerchantResult run_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    std::string handle_buy(Player& player, const std::string& arguments);

    std::string handle_sell(Player& player, const std::string& arguments);

    Marnie(const Marnie&) = delete;
    Marnie& operator=(const Marnie&) = delete;

private:
    Farm& farm;
    std::string merchant_name;
    std::unordered_map<AnimalType, ItemPrices> animal_prices;
    std::unordered_map<std::string, MerchantCommandHandler> command_handlers;

    void register_handlers();

    uint32_t buy_price_for(const AnimalData& animal) const;
    uint32_t sell_price_for(const AnimalData& animal) const;

    const AnimalData* find_animal(const std::string& alias) const;

    MerchantResult buy(Player& player, const std::string& arguments);
    MerchantResult sell(Player& player, const std::string& arguments);

    std::string catalog_text() const;

    static std::string animal_label(const AnimalData& animal, uint32_t quantity);
};

#endif  // MARNIE_H
