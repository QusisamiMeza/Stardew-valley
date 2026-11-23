#ifndef MARNIE_H
#define MARNIE_H

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

#include "../../farm/farm.h"
#include "../../player.h"

#include "merchant.h"

class Marnie: public Merchant {
public:
    explicit Marnie(Farm& farm);
    Marnie(Farm& farm, MarketPricingPtr pricing);

    const std::string& get_name() const override;

    std::string greeting() const override;

    std::string handle_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    std::string handle_buy(Player& player, const std::string& arguments);

    std::string handle_sell(Player& player, const std::string& arguments);

    Marnie(const Marnie&) = delete;
    Marnie& operator=(const Marnie&) = delete;

private:
    using CommandHandler = std::function<std::string(Player&, const std::string&)>;

    Farm& farm;
    std::string merchant_name;
    std::unordered_map<std::string, CommandHandler> command_handlers;

    void register_handlers();

    const AnimalData* find_animal(const std::string& alias) const;

    std::string catalog_text() const;

    static std::string animal_label(const AnimalData& animal, uint32_t quantity);
};

#endif  // MARNIE_H
