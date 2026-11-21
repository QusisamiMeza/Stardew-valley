#ifndef PIERRE_H
#define PIERRE_H

#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../config/economy_config.h"
#include "../../player.h"

#include "merchant.h"

using MerchantCommandHandler = std::function<std::string(Player&, const std::string&)>;

class Pierre: public Merchant {
public:
    explicit Pierre(const EconomyConfig& economy);

    const std::string& get_name() const override;

    std::string greeting() const override;

    std::string handle_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;

    std::string handle_buy(Player& player, const std::string& arguments);

    // /vender <producto> [cantidad] [calidad]: Pierre compra cultivos y productos animales.
    std::string handle_sell(Player& player, const std::string& arguments) const;

    Pierre(const Pierre&) = delete;
    Pierre& operator=(const Pierre&) = delete;

private:
    // Cada producto que compra se vende con su propia funcion, que lee el resto
    // de los argumentos a su manera (los cultivos tienen calidad, la leche no).
    using SellHandler = std::string (Pierre::*)(Player&, const CatalogItem&,
                                                std::istringstream&) const;

    struct SellEntry {
        CatalogItem item;
        SellHandler handler;
    };

    const std::vector<CatalogItem> catalog;
    const std::vector<CatalogItem> crop_catalog;
    const std::vector<CatalogItem> animal_catalog;

    std::string merchant_name;
    std::unordered_map<ItemType, ItemPrices> prices;
    std::unordered_map<std::string, MerchantCommandHandler> command_handlers;
    std::unordered_map<std::string, SellEntry> sell_entries;

    void register_handlers();

    void register_sell_entries();

    std::optional<ItemType> find_seed(const std::string& alias) const;

    std::string handle_catalog_query(Player& player, const std::string& arguments);

    std::string generate_catalog_text() const;

    uint32_t get_seed_price(ItemType seed_type) const;

    // Precio del config si lo hay, si no el de la tabla del cultivo o del animal.
    uint32_t get_sell_price(ItemType item_type) const;

    // Lee una cantidad positiva. Sin texto, deja la que ya tenia (el default).
    bool parse_quantity(const std::string& text, uint32_t& quantity) const;

    std::string sell_crop(Player& player, const CatalogItem& item,
                          std::istringstream& arguments) const;

    std::string sell_animal_product(Player& player, const CatalogItem& item,
                                    std::istringstream& arguments) const;
};

#endif  // PIERRE_H
