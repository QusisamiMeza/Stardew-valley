#include "robin.h"

#include <algorithm>
#include <charconv>
#include <sstream>
#include <string>
#include <utility>

Robin::Robin(const EconomyConfig& economy, MarketPricingPtr pricing):
        Merchant(std::move(pricing)),
        merchant_name("Robin"),
        products(),
        command_handlers(),
        prices(economy.prices),
        current_page(0) {
    build_catalog();
    register_handlers();
}

// ---------------------------------------------------------------------------
// Catalogo: 14 productos fijos, 2 paginas de 7.
// ---------------------------------------------------------------------------

void Robin::build_catalog() {
    // Pagina A (indices 0-6)
    products = {
            {ItemType::CHEST, "Cofre", "cofre", 50},
            {ItemType::FURNITURE_TABLE, "Mesa", "mesa", 60},
            {ItemType::FURNITURE_CHAIR, "Silla", "silla", 35},
            {ItemType::FURNITURE_LAMP, "Lampara", "lampara", 40},
            {ItemType::FURNITURE_RUG, "Alfombra", "alfombra", 55},
            {ItemType::FURNITURE_PLANT, "Planta", "planta", 30},
            {ItemType::FURNITURE_PAINTING, "Cuadro", "cuadro", 70},
            // Pagina B (indices 7-13)
            {ItemType::FURNITURE_VASE, "Florero", "florero", 40},
            {ItemType::FURNITURE_BOX, "Caja", "caja", 25},
            {ItemType::FURNITURE_SIGN, "Cartel", "cartel", 30},
            {ItemType::FURNITURE_SMALL_BENCH, "Banquito", "banquito", 35},
            {ItemType::FURNITURE_DECORATION, "Adorno", "adorno", 45},
            {ItemType::FURNITURE_SHRUB, "Arbusto", "arbusto", 50},
            {ItemType::FURNITURE_STATUE, "Estatua", "estatua", 90},
    };
}

void Robin::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player& player, const std::string& arguments) {
        return MerchantResult{true, handle_catalog_query(player, arguments)};
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return buy(player, arguments);
    };
}

// ---------------------------------------------------------------------------
// Interfaz publica
// ---------------------------------------------------------------------------

const std::string& Robin::get_name() const { return merchant_name; }

std::string Robin::greeting() const {
    return "Hola! Soy Robin, la carpintera del pueblo. "
           "Vendo decoraciones y cofres para tu hogar. "
           "Comandos disponibles: /consultar_catalogo, /comprar <producto> <cantidad>";
}

MerchantResult Robin::run_command(Player& player, const std::string& command_name,
                                  const std::string& arguments) {
    const auto it = command_handlers.find(command_name);
    if (it == command_handlers.end()) {
        return MerchantResult{false,
                              "No reconozco el comando '" + command_name +
                                      "'. Escribi /consultar_catalogo para ver mis productos "
                                      "disponibles."};
    }
    return it->second(player, arguments);
}

// Rota la pagina al avanzar el dia: 0 -> 1 -> 0 -> ...
void Robin::advance_day() { set_page(static_cast<std::uint8_t>(current_page + 1)); }

std::uint8_t Robin::page() const { return current_page; }

void Robin::set_page(std::uint8_t new_page) {
    if (products.empty()) {
        current_page = 0;
        return;
    }
    const std::size_t page_count = (products.size() + PRODUCTS_PER_PAGE - 1) / PRODUCTS_PER_PAGE;
    current_page = static_cast<std::uint8_t>(new_page % page_count);
}

// ---------------------------------------------------------------------------
// Paginado
// ---------------------------------------------------------------------------
//
// El vector `products` tiene 14 entradas. page_start() y page_end() devuelven
// el subrango visible hoy sin copiar nada.
//
//   current_page == 0  ->  indices 0..6   (pagina A)
//   current_page == 1  ->  indices 7..13  (pagina B)
//
// Si en el futuro se agrega un 15º producto, page_end() devuelve min(15, 14)
// = 14, asi que no hay que tocar nada mas.

std::size_t Robin::page_start() const {
    return static_cast<std::size_t>(current_page) * PRODUCTS_PER_PAGE;
}

std::size_t Robin::page_end() const {
    return std::min(page_start() + PRODUCTS_PER_PAGE, products.size());
}

std::optional<ItemType> Robin::find_visible_product(const std::string& alias) const {
    const auto begin = products.begin() + page_start();
    const auto end = products.begin() + page_end();
    const auto it = std::find_if(
            begin, end, [&alias](const Product& product) { return product.alias == alias; });
    if (it == end) {
        return std::nullopt;
    }
    return it->type;
}

std::uint32_t Robin::price_for(ItemType type) const {
    // Si la config tiene un precio explicito (aunque sea 0), lo usa.
    const auto it = prices.find(type);
    if (it != prices.end()) {
        return pricing()->buy_price(it->second.buy);
    }
    // Si no, busca el base_price en el catalogo.
    for (const Product& p: products) {
        // cppcheck-suppress useStlAlgorithm
        if (p.type == type) {
            return pricing()->buy_price(p.base_price);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Catalogo
// ---------------------------------------------------------------------------

std::string Robin::handle_catalog_query(Player& /*player*/, const std::string& /*arguments*/) {
    return generate_catalog_text();
}

std::string Robin::generate_catalog_text() const {
    std::ostringstream stream;
    stream << "Catalogo de Robin (pagina " << (current_page + 1) << "):\n";
    for (std::size_t i = page_start(); i < page_end(); ++i) {
        const Product& p = products[i];
        stream << "- " << p.alias << " (" << p.name << "): " << price_for(p.type) << " oro"
               << "  -> /comprar " << p.alias << " <cantidad>\n";
    }
    return stream.str();
}

// ---------------------------------------------------------------------------
// Compra
// ---------------------------------------------------------------------------

MerchantResult Robin::buy(Player& player, const std::string& arguments) {
    std::istringstream stream(arguments);
    std::string alias;
    std::string quantity_text;
    uint32_t quantity = 1;

    stream >> alias;
    if (stream >> quantity_text) {
        const char* begin = quantity_text.data();
        const char* end = begin + quantity_text.size();
        const auto [parsed_end, error] = std::from_chars(begin, end, quantity);
        if (error != std::errc{} || parsed_end != end) {
            return MerchantResult{false, "Uso: /comprar <producto> <cantidad>"};
        }
    }

    if (alias.empty() || quantity == 0) {
        return MerchantResult{false, "Uso: /comprar <producto> <cantidad>"};
    }

    const std::optional<ItemType> item_type = find_visible_product(alias);
    if (!item_type) {
        return MerchantResult{false, "'" + alias +
                                             "' no esta en mi catalogo de hoy. "
                                             "Escribi /consultar_catalogo para ver los productos "
                                             "disponibles."};
    }

    if (quantity > player.available_space_for(*item_type)) {
        return MerchantResult{false, "No tenes suficiente espacio en tu inventario."};
    }

    const uint64_t total_cost =
            static_cast<uint64_t>(price_for(*item_type)) * static_cast<uint64_t>(quantity);
    if (static_cast<uint64_t>(player.get_gold()) < total_cost) {
        return MerchantResult{false, "No tenes suficiente oro."};
    }

    const uint32_t leftover = player.add_item(*item_type, quantity);
    if (leftover > 0) {
        return MerchantResult{false, "No tenes suficiente espacio en tu inventario."};
    }

    player.remove_gold(static_cast<uint32_t>(total_cost));

    return MerchantResult{true, "Compraste " + std::to_string(quantity) + " " + alias + " por " +
                                        std::to_string(total_cost) + " de oro."};
}
