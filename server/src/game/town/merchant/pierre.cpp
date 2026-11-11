#include "pierre.h"

#include <charconv>
#include <sstream>

const std::vector<CatalogItem> Pierre::catalog = {
        {ItemType::STRAWBERRY_SEED, "Semilla de Frutilla", "frutilla"},
        {ItemType::GREEN_ONION_SEED, "Semilla de Cebolla de verdeo", "verdeo"},
        {ItemType::POTATO_SEED, "Semilla de Papa", "papa"},
        {ItemType::PUMPKIN_SEED, "Semilla de Calabaza", "calabaza"},
};

Pierre::Pierre(const EconomyConfig& economy):
        merchant_name("Pierre"), prices(economy.prices), command_handlers() {
    register_handlers();
}

void Pierre::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player& player, const std::string& arguments) {
        return handle_catalog_query(player, arguments);
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return handle_buy(player, arguments);
    };
}

const std::string& Pierre::get_name() const { return merchant_name; }

std::string Pierre::greeting() const {
    return "Hola! Soy Pierre, dueno de la tienda de semillas. "
           "Comandos disponibles: /consultar_catalogo, /comprar <semilla> <cantidad>";
}

std::string Pierre::handle_command(Player& player, const std::string& command_name,
                                   const std::string& arguments) {
    const auto iterator = command_handlers.find(command_name);
    if (iterator == command_handlers.end()) {
        return "No reconozco el comando '" + command_name +
               "'. Escribi /consultar_catalogo para ver mis productos disponibles";
    }

    return iterator->second(player, arguments);
}

std::string Pierre::handle_catalog_query(Player& player, const std::string& arguments) {
    return generate_catalog_text();
}

uint32_t Pierre::get_seed_price(ItemType seed_type) const {
    const auto iterator = prices.find(seed_type);
    if (iterator != prices.end()) {
        return iterator->second.buy;
    }
    return 0;
}

std::optional<ItemType> Pierre::find_seed(const std::string& alias) {
    for (const CatalogItem& item: catalog) {
        if (item.command_alias == alias) {
            return item.type;
        }
    }
    return std::nullopt;
}

std::string Pierre::generate_catalog_text() const {
    std::ostringstream stream;
    stream << "Catalogo de semillas:\n";

    for (const CatalogItem& item: catalog) {
        stream << "- " << item.command_alias << " (" << item.name
               << "): " << get_seed_price(item.type) << " oro"
               << "  -> /comprar " << item.command_alias << " <cantidad>\n";
    }

    return stream.str();
}

std::string Pierre::handle_buy(Player& player, const std::string& arguments) {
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
            return "Uso: /comprar <nombre_semilla> <cantidad>";
        }
    }

    if (item_name.empty() || quantity == 0) {
        return "Uso: /comprar <nombre_semilla> <cantidad>";
    }

    const std::optional<ItemType> seed_type = find_seed(item_name);
    if (!seed_type) {
        return "No vendo ese producto. Escribi /consultar_catalogo para ver mis semillas.";
    }

    if (quantity > player.available_space_for(*seed_type)) {
        return "No tenes suficiente espacio en tu inventario.";
    }

    const uint64_t total_cost =
            static_cast<uint64_t>(get_seed_price(*seed_type)) * static_cast<uint64_t>(quantity);
    if (static_cast<uint64_t>(player.get_gold()) < total_cost) {
        return "No tenes suficiente oro.";
    }

    const uint32_t leftover = player.add_item(*seed_type, quantity);
    if (leftover > 0) {
        return "No tenes suficiente espacio en tu inventario.";
    }

    // Si entraron todas, recién ahí cobramos.
    player.remove_gold(static_cast<uint32_t>(total_cost));

    return "Compraste " + std::to_string(quantity) + " semillas por " + std::to_string(total_cost) +
           " de oro.";
}
