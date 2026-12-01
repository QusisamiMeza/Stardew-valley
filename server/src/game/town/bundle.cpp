#include "bundle.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../farm/animal.h"
#include "../farm/farm.h"
#include "../player.h"
#include "../player_registry.h"

#include "town.h"

Bundle::Bundle(BundleType type, std::string name):
        type(type), name(std::move(name)), completed(false), reward_applied(false) {}

BundleType Bundle::get_type() const { return type; }

const std::string& Bundle::get_name() const { return name; }

bool Bundle::is_completed() const { return completed; }

void Bundle::force_complete() { completed = true; }

bool Bundle::is_reward_applied() const { return reward_applied; }

void Bundle::restore_state(bool completed_status, bool reward_applied_status) {
    completed = completed_status;
    reward_applied = reward_applied_status;
}

void Bundle::set_completed(bool status) { completed = status; }

void Bundle::write_progress(BundleSave& save) const {
    save.type = type;
    save.completed = completed;
    save.reward_applied = reward_applied;
}

void Bundle::read_progress(const BundleSave& save) {
    completed = save.completed;
    reward_applied = save.reward_applied;
}

bool Bundle::apply_reward(CommunityRewardContext& context) {
    if (!is_completed() || reward_applied) {
        return false;
    }
    reward_applied = true;
    execute_reward(context);
    context.events.record(GameEvent{.type = GameEventType::BUNDLE_COMPLETED});
    return true;
}

ItemBundle::ItemBundle(BundleType type, std::string name):
        Bundle(type, std::move(name)), requirements() {}

void ItemBundle::add_requirement(ItemType item_type, uint32_t quantity, Quality minimum_quality) {
    ItemRequirement requirement{item_type, quantity, 0, minimum_quality};
    requirements[item_type] = requirement;
}

bool ItemBundle::donate_item(ItemType item_type, uint32_t quantity, Quality quality) {
    if (quantity == 0) {
        return false;
    }

    auto iterator = requirements.find(item_type);
    if (iterator == requirements.end()) {
        return false;
    }

    ItemRequirement& requirement = iterator->second;
    if (static_cast<uint8_t>(quality) < static_cast<uint8_t>(requirement.minimum_quality)) {
        return false;
    }

    if (requirement.donated_quantity >= requirement.required_quantity) {
        return false;
    }

    const uint32_t needed = requirement.required_quantity - requirement.donated_quantity;
    const uint32_t to_add = (quantity > needed) ? needed : quantity;
    requirement.donated_quantity += to_add;

    if (is_completed()) {
        set_completed(true);
    }
    return true;
}

uint32_t ItemBundle::remaining_quantity(ItemType item_type, Quality quality) const {
    auto iterator = requirements.find(item_type);
    if (iterator == requirements.end()) {
        return 0;
    }

    const ItemRequirement& requirement = iterator->second;
    if (static_cast<uint8_t>(quality) < static_cast<uint8_t>(requirement.minimum_quality)) {
        return 0;
    }

    if (requirement.donated_quantity >= requirement.required_quantity) {
        return 0;
    }

    return requirement.required_quantity - requirement.donated_quantity;
}

bool ItemBundle::is_completed() const {
    if (Bundle::is_completed()) {
        return true;
    }
    // cppcheck-suppress useStlAlgorithm
    for (const auto& pair: requirements) {
        const ItemRequirement& requirement = pair.second;
        if (requirement.donated_quantity < requirement.required_quantity) {
            return false;
        }
    }
    return true;
}

const std::unordered_map<ItemType, ItemRequirement>& ItemBundle::get_requirements() const {
    return requirements;
}

void ItemBundle::write_progress(BundleSave& save) const {
    Bundle::write_progress(save);
    save.requirements.clear();
    for (const auto& [item_type, requirement]: requirements) {
        if (requirement.donated_quantity == 0) {
            continue;
        }
        save.requirements.push_back(BundleRequirementSave{item_type, requirement.donated_quantity});
    }
    std::sort(save.requirements.begin(), save.requirements.end(),
              [](const BundleRequirementSave& left, const BundleRequirementSave& right) {
                  return static_cast<uint8_t>(left.item_type) <
                         static_cast<uint8_t>(right.item_type);
              });
}

void ItemBundle::read_progress(const BundleSave& save) {
    Bundle::read_progress(save);
    for (const BundleRequirementSave& saved: save.requirements) {
        const auto iterator = requirements.find(saved.item_type);
        if (iterator == requirements.end()) {
            continue;
        }
        iterator->second.donated_quantity =
                std::min(saved.donated, iterator->second.required_quantity);
    }
}

CropsBundle::CropsBundle(): ItemBundle(BundleType::CROPS, "Set de cultivos") {
    add_requirement(ItemType::STRAWBERRY, 3, Quality::AMAZING);
    add_requirement(ItemType::GREEN_ONION, 3, Quality::AMAZING);
    add_requirement(ItemType::POTATO, 3, Quality::AMAZING);
    add_requirement(ItemType::PUMPKIN, 3, Quality::AMAZING);
}

void CropsBundle::execute_reward(CommunityRewardContext& context) {
    const uint32_t reward_quantity = 5;
    for (auto& pair: context.players.all()) {
        Player& player = pair.second;
        player.add_item(ItemType::STRAWBERRY_SEED, reward_quantity);
        player.add_item(ItemType::GREEN_ONION_SEED, reward_quantity);
        player.add_item(ItemType::POTATO_SEED, reward_quantity);
        player.add_item(ItemType::PUMPKIN_SEED, reward_quantity);
    }
}

MetalsBundle::MetalsBundle(): ItemBundle(BundleType::METALS, "Set de metales") {
    add_requirement(ItemType::COAL, 10, Quality::BASE);
    add_requirement(ItemType::LAPIS, 7, Quality::BASE);
    add_requirement(ItemType::SILVER, 5, Quality::BASE);
    add_requirement(ItemType::GOLD, 3, Quality::BASE);
}

void MetalsBundle::execute_reward(CommunityRewardContext& context) {
    const uint32_t reward_gold = 500;
    for (auto& pair: context.players.all()) {
        pair.second.add_gold(reward_gold);
    }
}

AnimalProductsBundle::AnimalProductsBundle():
        ItemBundle(BundleType::ANIMAL_PRODUCTS, "Set de productos animales") {
    add_requirement(ItemType::MILK, 5, Quality::BASE);
    add_requirement(ItemType::EGG, 10, Quality::BASE);
}

void AnimalProductsBundle::execute_reward(CommunityRewardContext& context) {
    const AnimalData* cow_data = animal_data(AnimalType::COW);
    const AnimalData* hen_data = animal_data(AnimalType::HEN);
    const auto& animal_prices = context.town.get_economy().animal_prices;

    if (context.farm.animal_capacity(AnimalType::COW) >= 1) {
        context.farm.add_animal(AnimalType::COW);
    } else if (cow_data != nullptr) {
        const auto cow_it = animal_prices.find(AnimalType::COW);
        const uint32_t cow_price =
                (cow_it != animal_prices.end()) ? cow_it->second.buy : cow_data->purchase_price;
        for (auto& pair: context.players.all()) {
            pair.second.add_gold(cow_price);
        }
    }

    for (uint32_t index = 0; index < 2; ++index) {
        if (context.farm.animal_capacity(AnimalType::HEN) >= 1) {
            context.farm.add_animal(AnimalType::HEN);
        } else if (hen_data != nullptr) {
            const auto hen_it = animal_prices.find(AnimalType::HEN);
            const uint32_t hen_price =
                    (hen_it != animal_prices.end()) ? hen_it->second.buy : hen_data->purchase_price;
            for (auto& pair: context.players.all()) {
                pair.second.add_gold(hen_price);
            }
        }
    }
}

MoneyBundle::MoneyBundle(): Bundle(BundleType::MONEY, "Set de dinero") {}

bool MoneyBundle::donate_gold(uint32_t amount) {
    if (amount == 0 || is_completed()) {
        return false;
    }
    donated_gold += amount;
    if (donated_gold >= required_gold) {
        set_completed(true);
    }
    return true;
}

uint32_t MoneyBundle::remaining_gold() const {
    if (is_completed()) {
        return 0;
    }
    return required_gold - donated_gold;
}

uint32_t MoneyBundle::get_donated_gold() const { return donated_gold; }

uint32_t MoneyBundle::get_required_gold() const { return required_gold; }

bool MoneyBundle::is_completed() const {
    if (Bundle::is_completed()) {
        return true;
    }
    return donated_gold >= required_gold;
}

void MoneyBundle::execute_reward(CommunityRewardContext& context) {
    context.town.trigger_next_day_market_bonus();
}

void MoneyBundle::write_progress(BundleSave& save) const {
    Bundle::write_progress(save);
    save.donated_gold = donated_gold;
}

void MoneyBundle::read_progress(const BundleSave& save) {
    Bundle::read_progress(save);
    donated_gold = std::min(save.donated_gold, required_gold);
}

CombatBundle::CombatBundle(): Bundle(BundleType::COMBAT, "Set de pelea") {}

void CombatBundle::register_skeleton_kill(uint32_t player_id, uint8_t room_level) {
    if (skeletons_completed) {
        return;
    }
    std::vector<uint8_t>& rooms = player_skeleton_rooms[player_id];
    bool already_visited = false;
    for (std::size_t index = 0; index < rooms.size(); ++index) {
        // cppcheck-suppress useStlAlgorithm
        if (rooms[index] == room_level) {
            already_visited = true;
            break;
        }
    }
    if (!already_visited) {
        rooms.push_back(room_level);
    }

    if (check_consecutive_skeleton_rooms(rooms)) {
        skeletons_completed = true;
        if (is_completed()) {
            set_completed(true);
        }
    }
}

bool CombatBundle::check_consecutive_skeleton_rooms(const std::vector<uint8_t>& room_levels) const {
    if (room_levels.size() < 3) {
        return false;
    }
    for (std::size_t outer = 0; outer < room_levels.size(); ++outer) {
        const uint8_t level = room_levels[outer];
        bool has_next = false;
        bool has_next_next = false;
        for (std::size_t inner = 0; inner < room_levels.size(); ++inner) {
            if (room_levels[inner] == level + 1) {
                has_next = true;
            }
            if (room_levels[inner] == level + 2) {
                has_next_next = true;
            }
        }
        if (has_next && has_next_next) {
            return true;
        }
    }
    return false;
}

void CombatBundle::register_vampire_kill(uint32_t player_id, uint32_t pair_id) {
    if (vampires_completed) {
        return;
    }
    uint32_t& kill_count = player_vampire_pair_kills[player_id][pair_id];
    kill_count += 1;
    if (kill_count >= 2) {
        vampires_completed = true;
        if (is_completed()) {
            set_completed(true);
        }
    }
}

void CombatBundle::register_orc_kill(uint32_t player_id, uint32_t group_id) {
    if (orcs_completed) {
        return;
    }
    uint32_t& kill_count = player_orc_group_kills[player_id][group_id];
    kill_count += 1;
    if (kill_count >= 4) {
        orcs_completed = true;
        if (is_completed()) {
            set_completed(true);
        }
    }
}

void CombatBundle::register_skull_survived(uint32_t) {
    if (skull_completed) {
        return;
    }
    skull_completed = true;
    if (is_completed()) {
        set_completed(true);
    }
}

bool CombatBundle::has_skeletons_completed() const { return skeletons_completed; }

bool CombatBundle::has_vampires_completed() const { return vampires_completed; }

bool CombatBundle::has_orcs_completed() const { return orcs_completed; }

bool CombatBundle::has_skull_completed() const { return skull_completed; }

bool CombatBundle::is_completed() const {
    if (Bundle::is_completed()) {
        return true;
    }
    return skeletons_completed && vampires_completed && orcs_completed && skull_completed;
}

void CombatBundle::write_progress(BundleSave& save) const {
    Bundle::write_progress(save);
    save.skeletons_completed = skeletons_completed;
    save.vampires_completed = vampires_completed;
    save.orcs_completed = orcs_completed;
    save.skull_completed = skull_completed;
}

void CombatBundle::read_progress(const BundleSave& save) {
    Bundle::read_progress(save);
    skeletons_completed = save.skeletons_completed;
    vampires_completed = save.vampires_completed;
    orcs_completed = save.orcs_completed;
    skull_completed = save.skull_completed;
}

void CombatBundle::execute_reward(CommunityRewardContext& context) {
    const uint16_t percentage = 25;
    for (auto& pair: context.players.all()) {
        pair.second.boost_vitality(percentage);
    }
}
