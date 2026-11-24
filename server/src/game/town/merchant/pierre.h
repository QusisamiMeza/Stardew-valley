#ifndef PIERRE_H
#define PIERRE_H

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../config/economy_config.h"
#include "../../farm/quality.h"
#include "../../player.h"

#include "merchant.h"

class Pierre: public Merchant {
public:
    explicit Pierre(const EconomyConfig& economy, MarketPricingPtr pricing = nullptr);

    const std::string& get_name() const override;

    std::string greeting() const override;

    MerchantResult run_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    std::string handle_buy(Player& player, const std::string& arguments);
    std::string handle_sell(Player& player, const std::string& arguments);

    Pierre(const Pierre&) = delete;
    Pierre& operator=(const Pierre&) = delete;

private:
    std::string merchant_name;
    std::vector<CatalogItem> seed_catalog;
    std::unordered_map<std::string, ItemType> sell_aliases;
    std::unordered_map<ItemType, uint32_t> default_crop_prices;
    std::unordered_map<ItemType, uint32_t> default_seed_prices;

    std::unordered_map<ItemType, ItemPrices> prices;
    std::unordered_map<std::string, MerchantCommandHandler> command_handlers;

    void register_handlers();
    void register_sell_aliases();
    void initialize_seed_catalog();
    void initialize_crop_prices();
    void initialize_seed_prices();

    std::optional<ItemType> find_seed(const std::string& alias) const;
    std::optional<ItemType> find_sell_item(const std::string& alias) const;

    MerchantResult buy(Player& player, const std::string& arguments);
    MerchantResult sell(Player& player, const std::string& arguments);
    std::string handle_catalog_query(const Player& player, const std::string& arguments);
    std::string generate_catalog_text() const;

    uint32_t get_seed_price(ItemType seed_type) const;
    uint32_t get_farm_product_base_price(ItemType item_type) const;
    bool is_crop(ItemType item_type) const;
};

#endif  // PIERRE_H
