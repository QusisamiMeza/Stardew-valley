#ifndef CLINT_H
#define CLINT_H

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../../../common/protocol/protocol_enums.h"
#include "../../../config/economy_config.h"
#include "../../dungeon/mineral_catalog.h"
#include "../../player.h"

#include "merchant.h"

class Clint: public Merchant {
public:
    Clint(const EconomyConfig& economy, const MineralTable& minerals,
          MarketPricingPtr pricing = nullptr);

    ~Clint() override = default;

    const std::string& get_name() const override;
    std::string greeting() const override;
    MerchantResult run_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    Clint(const Clint&) = delete;
    Clint& operator=(const Clint&) = delete;

private:
    std::string merchant_name;
    MineralCatalog catalog;
    std::unordered_map<ItemType, ItemPrices> prices;
    std::unordered_map<std::string, MerchantCommandHandler> command_handlers;
    std::unordered_map<std::string, ItemType> mineral_aliases;

    void register_handlers();
    void register_aliases();

    uint32_t sell_price_for(ItemType type) const;
    std::optional<ItemType> resolve_mineral_alias(const std::string& alias) const;
    std::string handle_catalog_query(Player& player, const std::string& arguments) const;
    MerchantResult sell(Player& player, const std::string& arguments) const;
};

#endif  // CLINT_H
