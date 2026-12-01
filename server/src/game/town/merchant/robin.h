#ifndef ROBIN_H
#define ROBIN_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../config/economy_config.h"
#include "../../player.h"

#include "merchant.h"

class Robin: public Merchant {
public:
    // `catalog` es lo que vende, en orden (GameData::robin_catalog). Muestra
    // PRODUCTS_PER_PAGE por dia. Un item sin nombre conocido se ignora.
    Robin(const EconomyConfig& economy, const std::vector<ItemType>& catalog,
          MarketPricingPtr pricing = nullptr);

    const std::string& get_name() const override;
    std::string greeting() const override;
    MerchantResult run_command(Player& player, const std::string& command_name,
                               const std::string& arguments) override;
    void advance_day() override;

    std::uint8_t page() const;
    void set_page(std::uint8_t new_page);

    Robin(const Robin&) = delete;
    Robin& operator=(const Robin&) = delete;

private:
    // Un producto del catalogo de Robin.
    struct Product {
        ItemType type = ItemType::NONE;
        std::string name;
        std::string alias;
    };

    std::string merchant_name;
    std::vector<Product> products;
    std::unordered_map<std::string, MerchantCommandHandler> command_handlers;
    std::unordered_map<ItemType, ItemPrices> prices;

    static inline const std::size_t PRODUCTS_PER_PAGE = 7;

    // Indice de pagina actual (0 o 1). Avanza con advance_day().
    std::uint8_t current_page = 0;

    void register_handlers();
    void build_catalog(const std::vector<ItemType>& catalog);

    // Rango de indices del vector `products` visibles hoy.
    std::size_t page_start() const;
    std::size_t page_end() const;

    // Busca un alias solo entre los productos de la pagina actual.
    // Devuelve nullopt si no esta en el catalogo de hoy.
    std::optional<ItemType> find_visible_product(const std::string& alias) const;

    // Precio de compra del config, con el bonus de mercado aplicado.
    std::uint32_t price_for(ItemType type) const;

    std::string handle_catalog_query(Player& player, const std::string& arguments);
    MerchantResult buy(Player& player, const std::string& arguments);
    std::string generate_catalog_text() const;
};

#endif  // ROBIN_H
