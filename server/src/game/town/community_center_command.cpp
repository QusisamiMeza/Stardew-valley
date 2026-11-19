#include "community_center_command.h"

#include <sstream>
#include <vector>

#include "../world.h"

CommunityCenterCommand::CommunityCenterCommand(World& world):
        world(world), donation_service(), bundle_aliases(), item_aliases() {
    initialize_aliases();
}

void CommunityCenterCommand::initialize_aliases() {
    bundle_aliases["cultivos"] = BundleType::CROPS;
    bundle_aliases["crops"] = BundleType::CROPS;
    bundle_aliases["metales"] = BundleType::METALS;
    bundle_aliases["metals"] = BundleType::METALS;
    bundle_aliases["animales"] = BundleType::ANIMAL_PRODUCTS;
    bundle_aliases["productos_animales"] = BundleType::ANIMAL_PRODUCTS;
    bundle_aliases["animal_products"] = BundleType::ANIMAL_PRODUCTS;

    item_aliases["frutilla"] = ItemType::STRAWBERRY;
    item_aliases["frutillas"] = ItemType::STRAWBERRY;
    item_aliases["cebolla_verdeo"] = ItemType::GREEN_ONION;
    item_aliases["cebolla"] = ItemType::GREEN_ONION;
    item_aliases["papa"] = ItemType::POTATO;
    item_aliases["papas"] = ItemType::POTATO;
    item_aliases["calabaza"] = ItemType::PUMPKIN;
    item_aliases["calabazas"] = ItemType::PUMPKIN;

    item_aliases["carbon"] = ItemType::COAL;
    item_aliases["lapis"] = ItemType::LAPIS;
    item_aliases["lapislazuli"] = ItemType::LAPIS;
    item_aliases["plata"] = ItemType::SILVER;
    item_aliases["oro"] = ItemType::GOLD;

    item_aliases["leche"] = ItemType::MILK;
    item_aliases["huevo"] = ItemType::EGG;
    item_aliases["huevos"] = ItemType::EGG;
}

std::string CommunityCenterCommand::execute(uint32_t player_id, const std::string& arguments) {
    std::istringstream stream(arguments);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }

    if (tokens.empty()) {
        return "Uso: /donar <bundle> <item> <cantidad> o /donar dinero <cantidad>";
    }

    const std::string first_argument = tokens[0];
    if (first_argument == "dinero" || first_argument == "oro") {
        if (tokens.size() < 2) {
            return "Uso: /donar dinero <cantidad>";
        }
        return handle_gold_donation(player_id, tokens[1]);
    }

    if (tokens.size() < 3) {
        return "Uso: /donar <bundle> <item> <cantidad>";
    }

    return handle_item_donation(player_id, tokens[0], tokens[1], tokens[2]);
}

std::string CommunityCenterCommand::handle_gold_donation(uint32_t player_id,
                                                         const std::string& amount_string) {
    uint32_t amount = 0;
    try {
        const int parsed_amount = std::stoi(amount_string);
        if (parsed_amount <= 0) {
            return "La cantidad de oro debe ser mayor a cero.";
        }
        amount = static_cast<uint32_t>(parsed_amount);
    } catch (...) {
        return "Cantidad de oro invalida.";
    }

    CommunityRewardContext reward_context = world.create_reward_context();
    const uint32_t donated =
            donation_service.donate_gold(world.get_map(), reward_context, player_id, amount);
    if (donated == 0) {
        return "No pudiste donar esa cantidad (debes estar en el centro comunitario y tener "
               "suficiente oro).";
    }

    return "Donaste " + std::to_string(donated) + " de oro al centro comunitario.";
}

std::string CommunityCenterCommand::handle_item_donation(uint32_t player_id,
                                                         const std::string& bundle_name,
                                                         const std::string& item_name,
                                                         const std::string& quantity_string) {
    const auto bundle_iterator = bundle_aliases.find(bundle_name);
    if (bundle_iterator == bundle_aliases.end()) {
        return "Bundle no reconocido. Opciones: cultivos, metales, animales, dinero.";
    }

    const auto item_iterator = item_aliases.find(item_name);
    if (item_iterator == item_aliases.end()) {
        return "Item no reconocido para donacion.";
    }

    uint32_t quantity = 0;
    try {
        const int parsed_quantity = std::stoi(quantity_string);
        if (parsed_quantity <= 0) {
            return "La cantidad a donar debe ser mayor a cero.";
        }
        quantity = static_cast<uint32_t>(parsed_quantity);
    } catch (...) {
        return "Cantidad de items invalida.";
    }

    const BundleType bundle_type = bundle_iterator->second;
    const ItemType item_type = item_iterator->second;

    CommunityRewardContext reward_context = world.create_reward_context();
    const uint32_t donated = donation_service.donate_item(
            world.get_map(), reward_context, player_id, bundle_type, item_type, quantity);
    if (donated == 0) {
        return "No pudiste donar el item (debes estar en el centro comunitario y tener la cantidad "
               "y calidad requerida).";
    }

    return "Donaste " + std::to_string(donated) + " unidades de " + item_name + " con exito.";
}
