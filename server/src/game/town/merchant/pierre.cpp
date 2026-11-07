#include "pierre.h"

#include <sstream>
#include <unordered_map>

Pierre::Pierre(const EconomyConfig& economy):
        merchant_name("pierre"),
        prices(economy.prices),
        command_handlers() {
    register_handlers();
}

void Pierre::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player& player, const std::string& arguments) {
        return handle_catalog_query(player, arguments);
    };
}

const std::string& Pierre::get_name() const {
    return merchant_name;
}

std::string Pierre::greeting() const {
    return "¡Hola! Soy Pierre, dueño de la tienda de semillas. Comanmdos disponibles: "
        "/consultar_catalogo";
}

std::string Pierre::handle_command(Player &player, const std::string &command_name, const std::string &arguments) {
    const auto iterator = command_handlers.find(command_name);
    if (iterator == command_handlers.end()) {
        return "No reconozco el comando '" + command_name + "'. Escribi /consultar-catalogo para ver mis productos disponibles";
    }

    return iterator->second(player, arguments);
}

std::string Pierre::handle_catalog_query(Player &player, const std::string &arguments) {
    return generate_catalog_text();
}

uint32_t Pierre::get_seed_price(ItemType seed_type) const {
    const auto iterator = prices.find(seed_type);
    if (iterator != prices.end()) {
        return iterator->second.buy;
    }
    return 0;
}

std::string Pierre::generate_catalog_text() const {
    const std::vector<CatalogItem> seeds_for_sale = {
        {ItemType::STRAWBERRY_SEED, "Semilla de Frutilla"},
        {ItemType::GREEN_ONION_SEED, "Semilla de Cebolla de verdeo"},
        {ItemType::POTATO_SEED, "Semilla de Papa"},
        {ItemType::PUMPKIN_SEED, "Semilla de Calabaza"}
    };

    std::ostringstream stream;
    stream << "Catalogo de semillas de Pierre:\n";

    for (const auto& item : seeds_for_sale) {
        stream << "- " << item.name << ": " << get_seed_price(item.type) << " oro\n";
    }

    return stream.str();
}
