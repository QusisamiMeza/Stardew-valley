#include "donation_commands.h"

namespace {
const char COMMAND[] = "/donar";
const char GOLD_ALIAS[] = "dinero";

const std::map<BundleType, std::string> BUNDLE_ALIAS = {
        {BundleType::CROPS, "cultivos"},
        {BundleType::METALS, "metales"},
        {BundleType::ANIMAL_PRODUCTS, "animales"},
};

const std::map<ItemType, std::string> ITEM_ALIAS = {
        {ItemType::STRAWBERRY, "frutilla"}, {ItemType::GREEN_ONION, "cebolla"},
        {ItemType::POTATO, "papa"},         {ItemType::PUMPKIN, "calabaza"},
        {ItemType::COAL, "carbon"},         {ItemType::LAPIS, "lapis"},
        {ItemType::SILVER, "plata"},        {ItemType::GOLD, "oro"},
        {ItemType::MILK, "leche"},          {ItemType::EGG, "huevo"},
};
}  // namespace

std::vector<std::string> DonationCommands::for_items(
        BundleType bundle, const std::map<ItemType, uint32_t>& amounts) const {
    std::vector<std::string> commands;
    for (const auto& [item, amount]: amounts) {
        if (amount == 0) {
            continue;
        }
        commands.push_back(std::string(COMMAND) + " " + BUNDLE_ALIAS.at(bundle) + " " +
                           ITEM_ALIAS.at(item) + " " + std::to_string(amount));
    }
    return commands;
}

std::string DonationCommands::for_gold(uint32_t amount) const {
    return std::string(COMMAND) + " " + GOLD_ALIAS + " " + std::to_string(amount);
}
