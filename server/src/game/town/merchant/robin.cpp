#include "robin.h"

#include <algorithm>
#include <charconv>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

Robin::Robin(const EconomyConfig& economy, const std::vector<ItemType>& catalog,
             MarketPricingPtr pricing):
        Merchant(std::move(pricing)),
        merchant_name("Robin"),
        products(),
        command_handlers(),
        prices(economy.prices),
        current_page(0) {
    build_catalog(catalog);
    register_handlers();
}

// ---------------------------------------------------------------------------
// Catalogo: la lista sale de GameData; el nombre y el alias de cada producto,
// de esta tabla. El alias es lo que se escribe en /comprar.
// ---------------------------------------------------------------------------

namespace {

struct ProductNames {
    const char* name;
    const char* alias;
};

const std::unordered_map<ItemType, ProductNames>& product_names() {
    static const std::unordered_map<ItemType, ProductNames> NAMES = {
            {ItemType::CHEST, {"Cofre", "cofre"}},
            {ItemType::FURNITURE_TABLE, {"Mesa", "mesa"}},
            {ItemType::FURNITURE_CHAIR, {"Silla", "silla"}},
            {ItemType::FURNITURE_LAMP, {"Lampara", "lampara"}},
            {ItemType::FURNITURE_RUG, {"Alfombra", "alfombra"}},
            {ItemType::FURNITURE_PLANT, {"Planta", "planta"}},
            {ItemType::FURNITURE_PAINTING, {"Cuadro", "cuadro"}},
            {ItemType::FURNITURE_VASE, {"Florero", "florero"}},
            {ItemType::FURNITURE_BOX, {"Caja", "caja"}},
            {ItemType::FURNITURE_SIGN, {"Cartel", "cartel"}},
            {ItemType::FURNITURE_SMALL_BENCH, {"Banquito", "banquito"}},
            {ItemType::FURNITURE_DECORATION, {"Adorno", "adorno"}},
            {ItemType::FURNITURE_SHRUB, {"Arbusto", "arbusto"}},
            {ItemType::FURNITURE_STATUE, {"Estatua", "estatua"}},
    };
    return NAMES;
}

}  // namespace

void Robin::build_catalog(const std::vector<ItemType>& catalog) {
    products.clear();
    for (const ItemType type: catalog) {
        const auto it = product_names().find(type);
        if (it == product_names().end()) {
            continue;
        }
        products.push_back(Product{type, it->second.name, it->second.alias});
    }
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
// page_start() y page_end() devuelven el subrango de `products` visible hoy
// sin copiar nada. Con los 14 productos por defecto:
//
//   current_page == 0  ->  indices 0..6   (pagina A)
//   current_page == 1  ->  indices 7..13  (pagina B)
//
// Con otra cantidad la ultima pagina puede quedar mas corta: page_end()
// nunca pasa de products.size().

std::size_t Robin::page_start() const {
    return static_cast<std::size_t>(current_page) * PRODUCTS_PER_PAGE;
}

std::size_t Robin::page_end() const {
    return std::min(page_start() + PRODUCTS_PER_PAGE, products.size());
}

std::optional<ItemType> Robin::find_visible_product(const std::string& alias) const {
    const std::size_t begin = page_start();
    const std::size_t end = page_end();
    for (std::size_t i = begin; i < end; ++i) {
        // cppcheck-suppress useStlAlgorithm
        if (products[i].alias == alias) {
            return products[i].type;
        }
    }
    return std::nullopt;
}

std::uint32_t Robin::price_for(ItemType type) const {
    // EconomyConfig trae precio para todo el catalogo; el 0 es solo por si faltara.
    const auto it = prices.find(type);
    const uint32_t base = (it != prices.end()) ? it->second.buy : 0;
    return pricing()->buy_price(base);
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
