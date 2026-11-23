#include "marnie.h"

#include <charconv>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace {

constexpr const char* BUY_USAGE = "Uso: /comprar <nombre_animal> <cantidad>";
constexpr const char* SELL_USAGE = "Uso: /vender <nombre_animal> <cantidad>";
constexpr const char* UNKNOWN_ANIMAL =
        "No trabajo con ese animal. Escribi /consultar_catalogo para ver mis animales.";

struct AnimalRequest {
    std::string alias;
    uint32_t quantity = 1;
};

std::optional<AnimalRequest> parse_request(const std::string& arguments) {
    std::istringstream stream(arguments);
    AnimalRequest request;
    std::string quantity_text;

    stream >> request.alias;
    if (stream >> quantity_text) {
        const char* begin = quantity_text.data();
        const char* end = begin + quantity_text.size();
        const auto [parsed_end, error] = std::from_chars(begin, end, request.quantity);
        if (error != std::errc{} || parsed_end != end) {
            return std::nullopt;
        }
    }

    if (request.alias.empty() || request.quantity == 0) {
        return std::nullopt;
    }
    return request;
}

}  // namespace

Marnie::Marnie(Farm& farm): Marnie(farm, nullptr) {}

Marnie::Marnie(Farm& farm, MarketPricingPtr pricing):
        Merchant(std::move(pricing)), farm(farm), merchant_name("Marnie"), command_handlers() {
    register_handlers();
}

void Marnie::register_handlers() {
    command_handlers["/consultar_catalogo"] = [this](Player&, const std::string&) {
        return catalog_text();
    };
    command_handlers["/comprar"] = [this](Player& player, const std::string& arguments) {
        return handle_buy(player, arguments);
    };
    command_handlers["/vender"] = [this](Player& player, const std::string& arguments) {
        return handle_sell(player, arguments);
    };
}

const std::string& Marnie::get_name() const { return merchant_name; }

std::string Marnie::greeting() const {
    return "Hola, soy Marnie. Comandos disponibles: /consultar_catalogo, /comprar, /vender";
}

std::string Marnie::handle_command(Player& player, const std::string& command_name,
                                   const std::string& arguments) {
    const auto iterator = command_handlers.find(command_name);
    if (iterator == command_handlers.end()) {
        return "No reconozco el comando '" + command_name +
               "'. Escribi /consultar_catalogo para ver mis animales.";
    }

    return iterator->second(player, arguments);
}

const AnimalData* Marnie::find_animal(const std::string& alias) const {
    for (const AnimalData& animal: all_animals()) {
        const std::string name(animal.name);
        if (alias == name || alias == name + "s") {
            return &animal;
        }
    }
    return nullptr;
}

std::string Marnie::catalog_text() const {
    std::ostringstream stream;
    stream << "Catalogo de animales de Marnie:\n";

    for (const AnimalData& animal: all_animals()) {
        const uint32_t buy_price = pricing()->buy_price(animal.purchase_price);
        stream << "- " << animal.name << ": " << buy_price << " oro (max "
               << static_cast<uint32_t>(animal.max_per_farm) << ")\n";
    }

    return stream.str();
}

std::string Marnie::animal_label(const AnimalData& animal, uint32_t quantity) {
    std::string label(animal.name);
    if (quantity != 1) {
        label += 's';
    }
    return label;
}

std::string Marnie::handle_buy(Player& player, const std::string& arguments) {
    const std::optional<AnimalRequest> request = parse_request(arguments);
    if (!request) {
        return BUY_USAGE;
    }

    const AnimalData* animal = find_animal(request->alias);
    if (animal == nullptr) {
        return UNKNOWN_ANIMAL;
    }

    if (static_cast<std::size_t>(request->quantity) > farm.animal_capacity(animal->type)) {
        return "No tenes espacio en la granja para esa cantidad de animales.";
    }

    const uint32_t unit_cost = pricing()->buy_price(animal->purchase_price);
    const uint64_t total_cost = static_cast<uint64_t>(unit_cost) * request->quantity;
    if (static_cast<uint64_t>(player.get_gold()) < total_cost) {
        return "No tenes suficiente oro.";
    }

    for (uint32_t i = 0; i < request->quantity; ++i) {
        farm.add_animal(animal->type);
    }

    // Si entraron todos, recién ahí cobramos.
    player.remove_gold(static_cast<uint32_t>(total_cost));

    return "Compraste " + std::to_string(request->quantity) + " " +
           animal_label(*animal, request->quantity) + " por " + std::to_string(total_cost) +
           " de oro.";
}

std::string Marnie::handle_sell(Player& player, const std::string& arguments) {
    const std::optional<AnimalRequest> request = parse_request(arguments);
    if (!request) {
        return SELL_USAGE;
    }

    const AnimalData* animal = find_animal(request->alias);
    if (animal == nullptr) {
        return UNKNOWN_ANIMAL;
    }

    if (farm.animal_count(animal->type) < request->quantity) {
        return "No tenes suficientes " + animal_label(*animal, 2) + " para vender.";
    }

    for (uint32_t i = 0; i < request->quantity; ++i) {
        farm.remove_animal(animal->type);
    }

    const uint32_t unit_sell_price = pricing()->sell_price(animal->purchase_price);
    const uint64_t total = static_cast<uint64_t>(unit_sell_price) * request->quantity;
    player.add_gold(static_cast<uint32_t>(total));

    return "Vendiste " + std::to_string(request->quantity) + " " +
           animal_label(*animal, request->quantity) + " por " + std::to_string(total) + " de oro.";
}
