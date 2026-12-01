#include "clint.h"

#include <charconv>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

Clint::Clint(const EconomyConfig& economy, const MineralTable& minerals, MarketPricingPtr pricing):
        Merchant(std::move(pricing)),
        merchant_name("clint"),
        catalog(minerals),
        prices(economy.prices),
        command_handlers(),
        mineral_aliases() {
    register_handlers();
    register_aliases();
}

void Clint::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player& player, const std::string& args) {
        return MerchantResult{true, handle_catalog_query(player, args)};
    };
    command_handlers["/vender"] = [this](Player& player, const std::string& args) {
        return sell(player, args);
    };
}

void Clint::register_aliases() {
    mineral_aliases["carbon"] = ItemType::COAL;
    mineral_aliases["orbe_carbon"] = ItemType::COAL;
    mineral_aliases["lapis"] = ItemType::LAPIS;
    mineral_aliases["lapislazuli"] = ItemType::LAPIS;
    mineral_aliases["orbe_lapis"] = ItemType::LAPIS;
    mineral_aliases["plata"] = ItemType::SILVER;
    mineral_aliases["orbe_plata"] = ItemType::SILVER;
    mineral_aliases["oro"] = ItemType::GOLD;
    mineral_aliases["orbe_oro"] = ItemType::GOLD;
}

const std::string& Clint::get_name() const { return merchant_name; }

std::string Clint::greeting() const {
    return "Hola, soy Clint, el herrero del pueblo. Compro los minerales que consigas en la "
           "mazmorra. Comandos: /consultar_catalogo, /vender <mineral> <cantidad>";
}

MerchantResult Clint::run_command(Player& player, const std::string& command_name,
                                  const std::string& arguments) {
    const auto it = command_handlers.find(command_name);
    if (it == command_handlers.end()) {
        return MerchantResult{false, "No reconozco ese comando. Usa /consultar_catalogo o /vender "
                                     "<mineral> <cantidad>."};
    }
    return it->second(player, arguments);
}

uint32_t Clint::sell_price_for(ItemType type) const {
    const auto it = prices.find(type);
    if (it == prices.end()) {
        return 0;
    }
    return pricing()->sell_price(it->second.sell);
}

std::optional<ItemType> Clint::resolve_mineral_alias(const std::string& alias) const {
    const auto it = mineral_aliases.find(alias);
    if (it == mineral_aliases.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::string Clint::handle_catalog_query(Player&, const std::string&) const {
    std::ostringstream ss;
    ss << "Catalogo de compra de Clint (Herrero):\n";
    const std::vector<ItemType> types = {ItemType::COAL, ItemType::LAPIS, ItemType::SILVER,
                                         ItemType::GOLD};
    for (const ItemType type: types) {
        const auto data = catalog.get_data(type);
        if (!data.has_value()) {
            continue;
        }
        ss << "- " << data->name << ": pago " << sell_price_for(type) << " de oro por unidad\n";
    }
    return ss.str();
}

MerchantResult Clint::sell(Player& player, const std::string& arguments) const {
    std::istringstream stream(arguments);
    std::string item_name;
    std::string quantity_text;
    uint32_t quantity = 1;

    stream >> item_name;
    if (stream >> quantity_text) {
        const char* begin = quantity_text.data();
        const char* end = begin + quantity_text.size();
        const auto [parsed_end, error] = std::from_chars(begin, end, quantity);
        if (error != std::errc{} || parsed_end != end) {
            return MerchantResult{false, "Uso: /vender <mineral> <cantidad>"};
        }
    }

    if (item_name.empty() || quantity == 0) {
        return MerchantResult{false, "Uso: /vender <mineral> <cantidad>"};
    }

    const auto mineral_opt = resolve_mineral_alias(item_name);
    if (!mineral_opt.has_value()) {
        return MerchantResult{false,
                              "No compro ese objeto. Solo compro minerales: carbon, lapis, plata y "
                              "oro."};
    }

    const ItemType type = *mineral_opt;
    if (player.count_item(type) < quantity) {
        return MerchantResult{false,
                              "No tenes suficientes unidades de ese mineral en tu inventario."};
    }

    const auto data_opt = catalog.get_data(type);
    if (!data_opt.has_value()) {
        return MerchantResult{false, "Error interno al consultar el valor del mineral."};
    }

    player.remove_item(type, quantity);
    const uint32_t unit_sell_price = sell_price_for(type);
    const uint32_t total_earned = unit_sell_price * quantity;
    player.add_gold(total_earned);

    return MerchantResult{true, "Le vendiste " + std::to_string(quantity) + " de " +
                                        data_opt->name + " a Clint por " +
                                        std::to_string(total_earned) + " de oro."};
}
