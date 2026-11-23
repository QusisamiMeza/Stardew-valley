#include "pierre.h"

#include <algorithm>
#include <charconv>
#include <sstream>
#include <string>
#include <utility>

Pierre::Pierre(const EconomyConfig& economy): Pierre(economy, nullptr) {}

Pierre::Pierre(const EconomyConfig& economy, MarketPricingPtr pricing):
        Merchant(std::move(pricing)),
        merchant_name("Pierre"),
        seed_catalog(),
        sell_aliases(),
        default_crop_prices(),
        prices(economy.prices),
        command_handlers() {
    initialize_seed_catalog();
    initialize_crop_prices();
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
        return handle_catalog_query(player, arguments);
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return handle_buy(player, arguments);
    };
    command_handlers["/vender"] = [this](Player& player, const std::string& arguments) {
        return handle_sell(player, arguments);
    };
}

const std::string& Pierre::get_name() const { return merchant_name; }

std::string Pierre::greeting() const {
    return "Hola! Soy Pierre, dueno de la tienda de semillas. "
           "Comandos disponibles: /consultar_catalogo, /comprar <semilla> <cantidad>, "
           "/vender <producto> <cantidad>";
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

std::string Pierre::handle_catalog_query(const Player& /*player*/,
                                         const std::string& /*arguments*/) {
    return generate_catalog_text();
}

uint32_t Pierre::get_seed_price(ItemType seed_type) const {
    const auto iterator = prices.find(seed_type);
    if (iterator != prices.end()) {
        return pricing()->buy_price(iterator->second.buy);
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
               << "): " << get_seed_price(item.type) << " oro" << "  -> /comprar "
               << item.command_alias << " <cantidad>\n";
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

    player.remove_gold(static_cast<uint32_t>(total_cost));

    return "Compraste " + std::to_string(quantity) + " semillas por " + std::to_string(total_cost) +
           " de oro.";
}

std::string Pierre::handle_sell(Player& player, const std::string& arguments) {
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
            return "Uso: /vender <producto> <cantidad>";
        }
    }

    if (item_name.empty() || quantity == 0) {
        return "Uso: /vender <producto> <cantidad>";
    }

    const std::optional<ItemType> item_type = find_sell_item(item_name);
    if (!item_type) {
        return "No le compro ese producto a vos.";
    }

    if (player.count_item(*item_type) < quantity) {
        return "No tenes suficiente cantidad de ese producto para vender.";
    }

    uint32_t remaining = quantity;
    uint64_t total_gold = 0;
    const Inventory current_inventory = player.to_inventory();

    for (uint8_t slot_index = 0; slot_index < current_inventory.slots.size() && remaining > 0;
         ++slot_index) {
        const InventorySlot& slot = current_inventory.slots[slot_index];
        if (slot.type != *item_type || slot.quantity == 0) {
            continue;
        }

        const uint32_t to_take = std::min(remaining, static_cast<uint32_t>(slot.quantity));
        const InventorySlot taken = player.take_from_slot(slot_index, to_take);
        if (taken.quantity == 0) {
            continue;
        }

        remaining -= taken.quantity;

        uint32_t unit_price = get_farm_product_base_price(*item_type);
        if (is_crop(*item_type)) {
            const Quality quality_level = static_cast<Quality>(taken.quality);
            unit_price = (unit_price * quality::price_multiplier_percent(quality_level)) / 100;
        }

        const uint32_t final_unit_price = pricing()->sell_price(unit_price);
        total_gold += static_cast<uint64_t>(final_unit_price) * taken.quantity;
    }

    player.add_gold(static_cast<uint32_t>(total_gold));

    return "Vendiste " + std::to_string(quantity) + " " + item_name + " por " +
           std::to_string(total_gold) + " de oro.";
}
