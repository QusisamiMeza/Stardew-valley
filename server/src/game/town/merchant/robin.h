#ifndef ROBIN_H
#define ROBIN_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../config/economy_config.h"
#include "../../player.h"

#include "merchant.h"

class Robin: public Merchant {
public:
    explicit Robin(const EconomyConfig& economy);

    const std::string& get_name() const override;

    std::string greeting() const override;

    std::string handle_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    void advance_day() override;

    std::string handle_buy(Player& player, const std::string& arguments);

    Robin(const Robin&) = delete;
    Robin& operator=(const Robin&) = delete;

private:
    using CommandHandler = std::function<std::string(Player&, const std::string&)>;

    static const std::size_t DAILY_CATALOG_SIZE = 7;

    const std::vector<CatalogItem> catalog;
    std::string merchant_name;
    std::unordered_map<ItemType, ItemPrices> prices;
    std::unordered_map<std::string, CommandHandler> command_handlers;
    std::size_t day_offset = 0;

    static std::vector<CatalogItem> build_catalog();

    void register_handlers();

    std::vector<CatalogItem> daily_catalog() const;

    std::optional<CatalogItem> find_daily_item(const std::string& alias) const;

    std::string handle_catalog_query(Player& player, const std::string& arguments) const;

    std::string generate_catalog_text() const;

    uint32_t get_item_price(ItemType item_type) const;
};

#endif  // ROBIN_H
