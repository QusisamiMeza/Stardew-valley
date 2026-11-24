#include "pierre.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace {

struct SellCatalogEntry {
    ItemType type;
    const char* alias;
    const char* name;
};

// Orden estable para el catalogo de compra.
constexpr std::array<SellCatalogEntry, 6> SELL_CATALOG = {{
        {ItemType::STRAWBERRY, "frutilla", "Frutilla"},
        {ItemType::GREEN_ONION, "verdeo", "Cebolla de verdeo"},
        {ItemType::POTATO, "papa", "Papa"},
        {ItemType::PUMPKIN, "calabaza", "Calabaza"},
        {ItemType::MILK, "leche", "Leche"},
        {ItemType::EGG, "huevo", "Huevo"},
}};

constexpr const char* INVALID_QUALITY =
        "Calidad invalida. Opciones: base, buena, excelente, increible, perfecta.";

uint8_t normalized_quality(uint8_t raw) { return raw < quality::LEVEL_COUNT ? raw : 0; }

std::optional<Quality> parse_quality(const std::string& text) {
    for (std::size_t index = 0; index < quality::LEVEL_COUNT; ++index) {
        const Quality level = static_cast<Quality>(index);
        if (text == quality::name_of(level)) {
            return level;
        }
    }
    return std::nullopt;
}

}  // namespace

Pierre::Pierre(const EconomyConfig& economy, MarketPricingPtr pricing):
        Merchant(std::move(pricing)),
        merchant_name("Pierre"),
        seed_catalog(),
        sell_aliases(),
        default_crop_prices(),
        default_seed_prices(),
        prices(economy.prices),
        command_handlers() {
    initialize_seed_catalog();
    initialize_crop_prices();
    initialize_seed_prices();
    register_sell_aliases();
    register_handlers();
}

void Pierre::initialize_seed_catalog() {
    seed_catalog = {
            {ItemType::STRAWBERRY_SEED, "Semilla de Frutilla", "frutilla"},
            {ItemType::GREEN_ONION_SEED, "Semilla de Cebolla de verdeo", "verdeo"},
            {ItemType::POTATO_SEED, "Semilla de Papa", "papa"},
            {ItemType::PUMPKIN_SEED, "Semilla de Calabaza", "calabaza"},
    };
}

void Pierre::initialize_crop_prices() {
    default_crop_prices[ItemType::STRAWBERRY] = 25;
    default_crop_prices[ItemType::GREEN_ONION] = 12;
    default_crop_prices[ItemType::POTATO] = 18;
    default_crop_prices[ItemType::PUMPKIN] = 50;
    default_crop_prices[ItemType::MILK] = 30;
    default_crop_prices[ItemType::EGG] = 3;
}

void Pierre::initialize_seed_prices() {
    default_seed_prices[ItemType::STRAWBERRY_SEED] = 10;
    default_seed_prices[ItemType::GREEN_ONION_SEED] = 5;
    default_seed_prices[ItemType::POTATO_SEED] = 8;
    default_seed_prices[ItemType::PUMPKIN_SEED] = 20;
}

void Pierre::register_sell_aliases() {
    sell_aliases["frutilla"] = ItemType::STRAWBERRY;
    sell_aliases["verdeo"] = ItemType::GREEN_ONION;
    sell_aliases["cebolla_de_verdeo"] = ItemType::GREEN_ONION;
    sell_aliases["papa"] = ItemType::POTATO;
    sell_aliases["calabaza"] = ItemType::PUMPKIN;
    sell_aliases["leche"] = ItemType::MILK;
    sell_aliases["huevo"] = ItemType::EGG;
    sell_aliases["huevos"] = ItemType::EGG;
}

void Pierre::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](const Player& player,
                                                     const std::string& arguments) {
        return MerchantResult{true, handle_catalog_query(player, arguments)};
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return buy(player, arguments);
    };
    command_handlers["/vender"] = [this](Player& player, const std::string& arguments) {
        return sell(player, arguments);
    };
}

const std::string& Pierre::get_name() const { return merchant_name; }

std::string Pierre::greeting() const {
    return "Hola! Soy Pierre, dueno de la tienda de semillas. "
           "Comandos disponibles: /consultar_catalogo, /comprar <semilla> <cantidad>, "
           "/vender <producto> <cantidad> [calidad]";
}

MerchantResult Pierre::run_command(Player& player, const std::string& command_name,
                                   const std::string& arguments) {
    const auto iterator = command_handlers.find(command_name);
    if (iterator == command_handlers.end()) {
        return MerchantResult{false,
                              "No reconozco el comando '" + command_name +
                                      "'. Escribi /consultar_catalogo para ver mis productos "
                                      "disponibles"};
    }

    return iterator->second(player, arguments);
}

std::string Pierre::handle_catalog_query(const Player& /*player*/,
                                         const std::string& /*arguments*/) {
    return generate_catalog_text();
}

uint32_t Pierre::get_seed_price(ItemType seed_type) const {
    const auto iterator = prices.find(seed_type);
    if (iterator != prices.end() && iterator->second.buy > 0) {
        return pricing()->buy_price(iterator->second.buy);
    }

    const auto default_it = default_seed_prices.find(seed_type);
    if (default_it != default_seed_prices.end()) {
        return pricing()->buy_price(default_it->second);
    }
    return 0;
}

uint32_t Pierre::get_farm_product_base_price(ItemType item_type) const {
    const auto price_it = prices.find(item_type);
    if (price_it != prices.end() && price_it->second.sell > 0) {
        return price_it->second.sell;
    }

    const auto default_it = default_crop_prices.find(item_type);
    if (default_it != default_crop_prices.end()) {
        return default_it->second;
    }
    return 0;
}

bool Pierre::is_crop(ItemType item_type) const {
    return item_type == ItemType::STRAWBERRY || item_type == ItemType::GREEN_ONION ||
           item_type == ItemType::POTATO || item_type == ItemType::PUMPKIN;
}

std::optional<ItemType> Pierre::find_seed(const std::string& alias) const {
    for (const CatalogItem& item: seed_catalog) {
        // cppcheck-suppress useStlAlgorithm
        if (item.command_alias == alias) {
            return item.type;
        }
    }
    return std::nullopt;
}

std::optional<ItemType> Pierre::find_sell_item(const std::string& alias) const {
    const auto iterator = sell_aliases.find(alias);
    if (iterator != sell_aliases.end()) {
        return iterator->second;
    }
    return std::nullopt;
}

std::string Pierre::generate_catalog_text() const {
    std::ostringstream stream;
    stream << "Catalogo de semillas:\n";

    for (const CatalogItem& item: seed_catalog) {
        stream << "- " << item.command_alias << " (" << item.name
               << "): " << get_seed_price(item.type) << " oro"
               << "  -> /comprar " << item.command_alias << " <cantidad>\n";
    }

    stream << "\nCompra de productos:\n";
    for (const SellCatalogEntry& entry: SELL_CATALOG) {
        const uint32_t base_price = get_farm_product_base_price(entry.type);
        stream << "- " << entry.alias << " (" << entry.name << "): ";

        if (is_crop(entry.type)) {
            for (std::size_t index = 0; index < quality::LEVEL_COUNT; ++index) {
                const Quality level = static_cast<Quality>(index);
                const uint32_t price = pricing()->sell_price(
                        (base_price * quality::price_multiplier_percent(level)) / 100);
                if (index > 0) {
                    stream << ", ";
                }
                stream << quality::name_of(level) << " " << price;
            }
            stream << " oro -> /vender " << entry.alias << " <cantidad> [calidad]\n";
        } else {
            stream << pricing()->sell_price(base_price) << " oro -> /vender " << entry.alias
                   << " <cantidad>\n";
        }
    }

    return stream.str();
}

std::string Pierre::handle_buy(Player& player, const std::string& arguments) {
    return buy(player, arguments).message;
}

MerchantResult Pierre::buy(Player& player, const std::string& arguments) {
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
            return MerchantResult{false, "Uso: /comprar <nombre_semilla> <cantidad>"};
        }
    }

    if (item_name.empty() || quantity == 0) {
        return MerchantResult{false, "Uso: /comprar <nombre_semilla> <cantidad>"};
    }

    const std::optional<ItemType> seed_type = find_seed(item_name);
    if (!seed_type) {
        return MerchantResult{false,
                              "No vendo ese producto. Escribi /consultar_catalogo para ver mis "
                              "semillas."};
    }

    if (quantity > player.available_space_for(*seed_type)) {
        return MerchantResult{false, "No tenes suficiente espacio en tu inventario."};
    }

    const uint64_t total_cost =
            static_cast<uint64_t>(get_seed_price(*seed_type)) * static_cast<uint64_t>(quantity);
    if (static_cast<uint64_t>(player.get_gold()) < total_cost) {
        return MerchantResult{false, "No tenes suficiente oro."};
    }

    const uint32_t leftover = player.add_item(*seed_type, quantity);
    if (leftover > 0) {
        return MerchantResult{false, "No tenes suficiente espacio en tu inventario."};
    }

    player.remove_gold(static_cast<uint32_t>(total_cost));

    return MerchantResult{true, "Compraste " + std::to_string(quantity) + " semillas por " +
                                        std::to_string(total_cost) + " de oro."};
}

std::string Pierre::handle_sell(Player& player, const std::string& arguments) {
    return sell(player, arguments).message;
}

MerchantResult Pierre::sell(Player& player, const std::string& arguments) {
    std::istringstream stream(arguments);
    std::string item_name;
    std::string quantity_text;
    std::string quality_text;
    uint32_t quantity = 1;

    stream >> item_name;
    if (stream >> quantity_text) {
        const char* begin = quantity_text.data();
        const char* end = begin + quantity_text.size();
        const auto [parsed_end, error] = std::from_chars(begin, end, quantity);
        if (error != std::errc{} || parsed_end != end) {
            return MerchantResult{false, "Uso: /vender <producto> <cantidad>"};
        }
    }

    if (item_name.empty() || quantity == 0) {
        return MerchantResult{false, "Uso: /vender <producto> <cantidad>"};
    }

    std::optional<Quality> requested_quality;
    if (stream >> quality_text) {
        requested_quality = parse_quality(quality_text);
        if (!requested_quality.has_value()) {
            return MerchantResult{false, INVALID_QUALITY};
        }
    }

    const std::optional<ItemType> item_type = find_sell_item(item_name);
    if (!item_type) {
        return MerchantResult{false, "No compro ese producto."};
    }

    const Inventory current_inventory = player.to_inventory();
    std::array<uint32_t, quality::LEVEL_COUNT> available{};
    for (const InventorySlot& slot: current_inventory.slots) {
        if (slot.type != *item_type || slot.quantity == 0) {
            continue;
        }
        available[normalized_quality(slot.quality)] += slot.quantity;
    }

    std::array<uint32_t, quality::LEVEL_COUNT> to_sell{};
    uint32_t remaining = quantity;
    if (requested_quality.has_value()) {
        const uint8_t level = static_cast<uint8_t>(*requested_quality);
        if (available[level] < quantity) {
            return MerchantResult{false,
                                  "No tenes suficiente cantidad de ese producto con calidad " +
                                          std::string(quality::name_of(*requested_quality)) +
                                          " para vender."};
        }
        to_sell[level] = quantity;
        remaining = 0;
    } else {
        // Sin calidad explicita se vende de peor a mejor: primero lo base y
        // al final lo perfecto.
        for (std::size_t level = 0; level < quality::LEVEL_COUNT && remaining > 0; ++level) {
            const uint32_t taken = std::min(remaining, available[level]);
            to_sell[level] = taken;
            remaining -= taken;
        }
        if (remaining > 0) {
            return MerchantResult{false,
                                  "No tenes suficiente cantidad de ese producto para vender."};
        }
    }

    const uint32_t base_price = get_farm_product_base_price(*item_type);
    uint64_t total_gold = 0;
    uint32_t sold = 0;
    std::array<uint32_t, quality::LEVEL_COUNT> sold_by_quality{};

    for (uint8_t slot_index = 0; slot_index < current_inventory.slots.size(); ++slot_index) {
        const InventorySlot& slot = current_inventory.slots[slot_index];
        if (slot.type != *item_type || slot.quantity == 0) {
            continue;
        }

        const uint8_t level = normalized_quality(slot.quality);
        if (to_sell[level] == 0) {
            continue;
        }

        const uint32_t to_take = std::min(to_sell[level], static_cast<uint32_t>(slot.quantity));
        const InventorySlot taken = player.take_from_slot(slot_index, to_take);
        if (taken.quantity == 0) {
            continue;
        }

        to_sell[level] -= taken.quantity;
        sold += taken.quantity;
        sold_by_quality[level] += taken.quantity;

        uint32_t unit_price = base_price;
        if (is_crop(*item_type)) {
            const Quality quality_level = static_cast<Quality>(level);
            unit_price = (unit_price * quality::price_multiplier_percent(quality_level)) / 100;
        }

        const uint32_t final_unit_price = pricing()->sell_price(unit_price);
        total_gold += static_cast<uint64_t>(final_unit_price) * taken.quantity;
    }

    player.add_gold(static_cast<uint32_t>(total_gold));

    std::string message = "Vendiste " + std::to_string(sold) + " " + item_name;
    std::size_t distinct_qualities = 0;
    // cppcheck-suppress useStlAlgorithm
    for (const uint32_t count: sold_by_quality) {
        if (count > 0) {
            // cppcheck-suppress useStlAlgorithm
            ++distinct_qualities;
        }
    }
    if (distinct_qualities > 1) {
        message += " (";
        bool first = true;
        for (std::size_t level = 0; level < quality::LEVEL_COUNT; ++level) {
            if (sold_by_quality[level] == 0) {
                continue;
            }
            if (!first) {
                message += ", ";
            }
            first = false;
            message += std::to_string(sold_by_quality[level]) + " " +
                       quality::name_of(static_cast<Quality>(level));
        }
        message += ")";
    }
    message += " por " + std::to_string(total_gold) + " de oro.";

    return MerchantResult{true, message};
}
