#ifndef PIERRE_H
#define PIERRE_H

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../config/economy_config.h"
#include "../../player.h"
#include "merchant.h"

const std::vector<std::string> AVAILABLE_COMMANDS = {"/consultar_catalogo"};

using MerchantCommandHandler = std::function<std::string(Player&, const std::string&)>;

class Pierre : public Merchant {
    public:
        explicit Pierre(const EconomyConfig& economy);

        const std::string& get_name() const override;

        std::string greeting() const override;

        std::string handle_command(Player& player, const std::string& command_name,
                                   const std::string& arguments) override;

        std::string handle_buy(Player& player, const std::string& arguments);

        Pierre(const Pierre&) = delete;
        Pierre& operator=(const Pierre&) = delete;

    private:
        static const std::vector<CatalogItem> catalog;

        std::string merchant_name;
        std::unordered_map<ItemType, ItemPrices> prices;
        std::unordered_map<std::string, MerchantCommandHandler> command_handlers;

        void register_handlers();

        static std::optional<ItemType> find_seed(const std::string& alias);

        std::string handle_catalog_query(Player& player, const std::string& arguments);

        std::string generate_catalog_text() const;

        uint32_t get_seed_price(ItemType seed_type) const;
};

#endif // PIERRE_H
