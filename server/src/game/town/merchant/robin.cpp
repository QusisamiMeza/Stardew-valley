#include "robin.h"

#include <charconv>
#include <sstream>

#include "../../farm/decoration.h"

std::vector<CatalogItem> Robin::build_catalog() {
    std::vector<CatalogItem> items;
    items.reserve(1 + DECORATION_COUNT);
    items.push_back({ItemType::CHEST, "Cofre", "cofre"});
    for (const DecorationData& deco: all_decorations()) {
        // cppcheck-suppress useStlAlgorithm
        items.push_back({deco.item, deco.name, deco.command_alias});
    }
    return items;
}

Robin::Robin(const EconomyConfig& economy):
        catalog(build_catalog()),
        merchant_name("Robin"),
        prices(economy.prices),
        command_handlers() {
    register_handlers();
}

void Robin::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player& player, const std::string& arguments) {
        return handle_catalog_query(player, arguments);
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return handle_buy(player, arguments);
    };
}

const std::string& Robin::get_name() const { return merchant_name; }

std::string Robin::greeting() const {
    return "Hola! Soy Robin, la carpintera del pueblo. "
           "Comandos disponibles: /consultar_catalogo, /comprar <producto> <cantidad>";
}

std::string Robin::handle_command(Player& player, const std::string& command_name,
                                  const std::string& arguments) {
    const auto iterator = command_handlers.find(command_name);
    if (iterator == command_handlers.end()) {
        return "No reconozco el comando '" + command_name +
               "'. Escribi /consultar_catalogo para ver mis productos disponibles.";
    }

    return iterator->second(player, arguments);
}

void Robin::advance_day() {
    if (catalog.size() <= DAILY_CATALOG_SIZE) {
        return;
    }
    day_offset = (day_offset + DAILY_CATALOG_SIZE) % catalog.size();
}

std::vector<CatalogItem> Robin::daily_catalog() const {
    if (catalog.size() <= DAILY_CATALOG_SIZE) {
        return catalog;
    }

    std::vector<CatalogItem> items;
    items.reserve(DAILY_CATALOG_SIZE);
    for (std::size_t i = 0; i < DAILY_CATALOG_SIZE; ++i) {
        items.push_back(catalog[(day_offset + i) % catalog.size()]);
    }
    return items;
}

std::optional<CatalogItem> Robin::find_daily_item(const std::string& alias) const {
    for (const CatalogItem& item: daily_catalog()) {
        // cppcheck-suppress useStlAlgorithm
        if (item.command_alias == alias) {
            return item;
        }
    }
    return std::nullopt;
}

uint32_t Robin::get_item_price(ItemType item_type) const {
    const auto iterator = prices.find(item_type);
    if (iterator != prices.end() && iterator->second.buy > 0) {
        return apply_buy_bonus(iterator->second.buy);
    }
    if (const DecorationData* deco = decoration_by_item(item_type)) {
        return apply_buy_bonus(deco->default_price);
    }
    return 0;
}

std::string Robin::handle_catalog_query(Player&, const std::string&) const {
    return generate_catalog_text();
}

std::string Robin::generate_catalog_text() const {
    std::ostringstream stream;
    stream << "Catalogo de carpinteria de Robin:\n";

    for (const CatalogItem& item: daily_catalog()) {
        stream << "- " << item.command_alias << " (" << item.name
               << "): " << get_item_price(item.type) << " oro"
               << "  -> /comprar " << item.command_alias << " <cantidad>\n";
    }

    return stream.str();
}

std::string Robin::handle_buy(Player& player, const std::string& arguments) {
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
            return "Uso: /comprar <producto> <cantidad>";
        }
    }

    if (item_name.empty() || quantity == 0) {
        return "Uso: /comprar <producto> <cantidad>";
    }

    const std::optional<CatalogItem> item = find_daily_item(item_name);
    if (!item) {
        return "No vendo ese producto hoy. Escribi /consultar_catalogo para ver mis productos.";
    }

    if (quantity > player.available_space_for(item->type)) {
        return "No tenes suficiente espacio en tu inventario.";
    }

    const uint64_t total_cost =
            static_cast<uint64_t>(get_item_price(item->type)) * static_cast<uint64_t>(quantity);
    if (static_cast<uint64_t>(player.get_gold()) < total_cost) {
        return "No tenes suficiente oro.";
    }

    const uint32_t leftover = player.add_item(item->type, quantity);
    if (leftover > 0) {
        return "No tenes suficiente espacio en tu inventario.";
    }

    player.remove_gold(static_cast<uint32_t>(total_cost));

    return "Compraste " + std::to_string(quantity) + " " + item->name + " por " +
           std::to_string(total_cost) + " de oro.";
}
