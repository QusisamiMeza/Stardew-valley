#include "pierre.h"

#include <charconv>

#include "../../farm/animal.h"
#include "../../farm/crop.h"
#include "../../farm/quality.h"

const char SELL_CROP_USAGE[] =
        "Uso: /vender <cultivo> <cantidad> [calidad] (base, buena, excelente, increible, perfecta)";
const char SELL_ANIMAL_USAGE[] = "Uso: /vender <leche|huevo> <cantidad>";

// Los catalogos van primero porque asi estan declarados en el header.
Pierre::Pierre(const EconomyConfig& economy):
        catalog({
                {ItemType::STRAWBERRY_SEED, "Semilla de Frutilla", "frutilla"},
                {ItemType::GREEN_ONION_SEED, "Semilla de Cebolla de verdeo", "cebolla"},
                {ItemType::POTATO_SEED, "Semilla de Papa", "papa"},
                {ItemType::PUMPKIN_SEED, "Semilla de Calabaza", "calabaza"},
        }),
        crop_catalog({
                {ItemType::STRAWBERRY, "Frutilla", "frutilla"},
                {ItemType::GREEN_ONION, "Cebolla de verdeo", "cebolla"},
                {ItemType::POTATO, "Papa", "papa"},
                {ItemType::PUMPKIN, "Calabaza", "calabaza"},
        }),
        animal_catalog({
                {ItemType::MILK, "Leche", "leche"},
                {ItemType::EGG, "Huevo", "huevo"},
        }),
        merchant_name("Pierre"),
        prices(economy.prices),
        command_handlers(),
        sell_entries() {
    register_handlers();
    register_sell_entries();
}

void Pierre::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player& player, const std::string& arguments) {
        return handle_catalog_query(player, arguments);
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return handle_buy(player, arguments);
    };
    command_handlers["/vender"] = [this](Player& player, const std::string& arguments) {
        return handle_sell(player, arguments);
    };
}

// Una entrada por nombre: el catalogo dice que es y la funcion como se vende.
void Pierre::register_sell_entries() {
    for (const CatalogItem& item: crop_catalog) {
        sell_entries[item.command_alias] = SellEntry{item, &Pierre::sell_crop};
    }
    for (const CatalogItem& item: animal_catalog) {
        sell_entries[item.command_alias] = SellEntry{item, &Pierre::sell_animal_product};
    }
}

const std::string& Pierre::get_name() const { return merchant_name; }

std::string Pierre::greeting() const {
    return "Hola! Soy Pierre, dueno de la tienda de semillas. "
           "Comandos disponibles: /consultar_catalogo, /comprar <semilla> <cantidad>, "
           "/vender <producto> <cantidad> [calidad]";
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

std::string Pierre::handle_catalog_query(Player& /*player*/, const std::string& /*arguments*/) {
    return generate_catalog_text();
}

uint32_t Pierre::get_seed_price(ItemType seed_type) const {
    const auto iterator = prices.find(seed_type);
    if (iterator != prices.end()) {
        return apply_buy_bonus(iterator->second.buy);
    }
    return 0;
}

uint32_t Pierre::get_sell_price(ItemType item_type) const {
    uint32_t base = 0;
    const auto iterator = prices.find(item_type);
    if (iterator != prices.end() && iterator->second.sell > 0) {
        base = iterator->second.sell;
    } else if (const CropData* crop = crop_by_product(item_type)) {
        base = crop->base_price;
    } else if (const AnimalData* animal = animal_by_product(item_type)) {
        base = animal->product_sell_price;
    }
    return apply_sell_bonus(base);
}

bool Pierre::parse_quantity(const std::string& text, uint32_t& quantity) const {
    if (text.empty()) {
        return true;
    }
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto [parsed_end, error] = std::from_chars(begin, end, quantity);
    return error == std::errc{} && parsed_end == end && quantity > 0;
}

std::optional<ItemType> Pierre::find_seed(const std::string& alias) const {
    for (const CatalogItem& item: catalog) {
        // cppcheck-suppress useStlAlgorithm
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

    stream << "Compro cultivos (precio base x calidad):\n";
    for (const CatalogItem& item: crop_catalog) {
        stream << "- " << item.command_alias << " (" << item.name
               << "): " << get_sell_price(item.type) << " oro"
               << "  -> /vender " << item.command_alias << " <cantidad> [calidad]\n";
    }

    stream << "Compro productos animales:\n";
    for (const CatalogItem& item: animal_catalog) {
        stream << "- " << item.command_alias << " (" << item.name
               << "): " << get_sell_price(item.type) << " oro"
               << "  -> /vender " << item.command_alias << " <cantidad>\n";
    }

    return stream.str();
}

std::string Pierre::handle_buy(Player& player, const std::string& arguments) {
    std::istringstream stream(arguments);
    std::string item_name;
    std::string quantity_text;
    uint32_t quantity = 1;

    stream >> item_name >> quantity_text;
    if (item_name.empty() || !parse_quantity(quantity_text, quantity)) {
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

std::string Pierre::handle_sell(Player& player, const std::string& arguments) const {
    std::istringstream stream(arguments);
    std::string alias;
    stream >> alias;

    const auto iterator = sell_entries.find(alias);
    if (iterator == sell_entries.end()) {
        return "No compro ese producto. Escribi /consultar_catalogo para ver que compro.";
    }
    return (this->*(iterator->second.handler))(player, iterator->second.item, stream);
}

std::string Pierre::sell_crop(Player& player, const CatalogItem& item,
                              std::istringstream& arguments) const {
    std::string quantity_text;
    std::string quality_text;
    std::string extra;
    arguments >> quantity_text >> quality_text >> extra;

    uint32_t quantity = 1;
    if (!parse_quantity(quantity_text, quantity) || !extra.empty()) {
        return SELL_CROP_USAGE;
    }

    // Sin calidad se vende la base.
    Quality quality = Quality::BASE;
    if (!quality_text.empty()) {
        const std::optional<Quality> parsed = quality::from_name(quality_text);
        if (!parsed.has_value()) {
            return "Calidad invalida. Calidades disponibles: base, buena, excelente, increible, "
                   "perfecta.";
        }
        quality = *parsed;
    }

    if (player.count_item_exact(item.type, quality) < quantity) {
        return "No tenes suficientes unidades de " + item.name + " de calidad " +
               quality::name_of(quality) + " en tu inventario.";
    }

    const uint32_t unit_price = quality::price_for(get_sell_price(item.type), quality);
    const uint32_t total_earned = unit_price * quantity;

    player.remove_item_exact(item.type, quantity, quality);
    player.add_gold(total_earned);

    return "Le vendiste " + std::to_string(quantity) + " " + item.name + " (" +
           quality::name_of(quality) + ") a Pierre por " + std::to_string(total_earned) +
           " de oro.";
}

std::string Pierre::sell_animal_product(Player& player, const CatalogItem& item,
                                        std::istringstream& arguments) const {
    std::string quantity_text;
    std::string extra;
    arguments >> quantity_text >> extra;

    if (!extra.empty()) {
        return item.name + " no tiene calidad. " + SELL_ANIMAL_USAGE;
    }

    uint32_t quantity = 1;
    if (!parse_quantity(quantity_text, quantity)) {
        return SELL_ANIMAL_USAGE;
    }

    if (player.count_item(item.type) < quantity) {
        return "No tenes suficientes unidades de " + item.name + " en tu inventario.";
    }

    const uint32_t total_earned = get_sell_price(item.type) * quantity;

    player.remove_item(item.type, quantity);
    player.add_gold(total_earned);

    return "Le vendiste " + std::to_string(quantity) + " " + item.name + " a Pierre por " +
           std::to_string(total_earned) + " de oro.";
}
