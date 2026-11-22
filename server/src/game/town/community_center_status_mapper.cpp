#include "community_center_status_mapper.h"

#include <utility>
#include <vector>

CommunityCenterStatusMapper::CommunityCenterStatusMapper(): bundle_mappers() {
    initialize_mappers();
}

void CommunityCenterStatusMapper::initialize_mappers() {
    bundle_mappers[BundleType::CROPS] = [this](const Bundle& bundle, BundleStatus& status) {
        map_item_bundle(bundle, status);
    };
    bundle_mappers[BundleType::METALS] = [this](const Bundle& bundle, BundleStatus& status) {
        map_item_bundle(bundle, status);
    };
    bundle_mappers[BundleType::ANIMAL_PRODUCTS] = [this](const Bundle& bundle,
                                                         BundleStatus& status) {
        map_item_bundle(bundle, status);
    };
    bundle_mappers[BundleType::MONEY] = [this](const Bundle& bundle, BundleStatus& status) {
        map_money_bundle(bundle, status);
    };
    bundle_mappers[BundleType::COMBAT] = [this](const Bundle& bundle, BundleStatus& status) {
        map_combat_bundle(bundle, status);
    };
}

CommunityCenterStatus CommunityCenterStatusMapper::map(
        const CommunityCenter& community_center) const {
    CommunityCenterStatus center_status;
    center_status.is_completed = community_center.is_completed();

    const std::vector<CommunityRoom>& rooms = community_center.get_rooms();
    // cppcheck-suppress useStlAlgorithm
    for (const CommunityRoom& room: rooms) {
        const std::vector<std::unique_ptr<Bundle>>& bundles = room.get_bundles();
        // cppcheck-suppress useStlAlgorithm
        for (const std::unique_ptr<Bundle>& bundle_pointer: bundles) {
            if (bundle_pointer == nullptr) {
                continue;
            }

            BundleStatus bundle_status;
            bundle_status.type = bundle_pointer->get_type();
            bundle_status.is_completed = bundle_pointer->is_completed();

            const auto mapper_iterator = bundle_mappers.find(bundle_status.type);
            if (mapper_iterator != bundle_mappers.end()) {
                mapper_iterator->second(*bundle_pointer, bundle_status);
            }

            center_status.bundles.push_back(std::move(bundle_status));
        }
    }

    return center_status;
}

void CommunityCenterStatusMapper::map_item_bundle(const Bundle& bundle,
                                                  BundleStatus& status) const {
    const ItemBundle* item_bundle = dynamic_cast<const ItemBundle*>(&bundle);
    if (item_bundle == nullptr) {
        return;
    }

    const auto& requirements = item_bundle->get_requirements();
    status.items.reserve(requirements.size());

    // cppcheck-suppress useStlAlgorithm
    for (const auto& pair: requirements) {
        const ItemRequirement& requirement = pair.second;
        BundleItemStatus item_status;
        item_status.item_type = requirement.item_type;
        item_status.minimum_quality = requirement.minimum_quality;
        item_status.required_quantity = requirement.required_quantity;
        item_status.donated_quantity = requirement.donated_quantity;

        if (requirement.donated_quantity >= requirement.required_quantity) {
            item_status.remaining_quantity = 0;
        } else {
            item_status.remaining_quantity =
                    requirement.required_quantity - requirement.donated_quantity;
        }

        status.items.push_back(item_status);
    }
}

void CommunityCenterStatusMapper::map_money_bundle(const Bundle& bundle,
                                                   BundleStatus& status) const {
    const MoneyBundle* money_bundle = dynamic_cast<const MoneyBundle*>(&bundle);
    if (money_bundle == nullptr) {
        return;
    }

    status.required_gold = money_bundle->get_required_gold();
    status.donated_gold = money_bundle->get_donated_gold();
    status.remaining_gold = money_bundle->remaining_gold();
}

void CommunityCenterStatusMapper::map_combat_bundle(const Bundle& bundle,
                                                    BundleStatus& status) const {
    const CombatBundle* combat_bundle = dynamic_cast<const CombatBundle*>(&bundle);
    if (combat_bundle == nullptr) {
        return;
    }

    const bool bundle_completed = combat_bundle->is_completed();

    CombatRequirementStatus skeleton_requirement;
    skeleton_requirement.enemy_type = EnemyType::SKELETON;
    skeleton_requirement.is_completed =
            combat_bundle->has_skeletons_completed() || bundle_completed;
    status.combat_requirements.push_back(skeleton_requirement);

    CombatRequirementStatus vampire_requirement;
    vampire_requirement.enemy_type = EnemyType::MALE_VAMPIRE;
    vampire_requirement.is_completed =
            combat_bundle->has_vampires_completed() || bundle_completed;
    status.combat_requirements.push_back(vampire_requirement);

    CombatRequirementStatus orc_requirement;
    orc_requirement.enemy_type = EnemyType::ORC;
    orc_requirement.is_completed = combat_bundle->has_orcs_completed() || bundle_completed;
    status.combat_requirements.push_back(orc_requirement);

    CombatRequirementStatus skull_requirement;
    skull_requirement.enemy_type = EnemyType::SKULL;
    skull_requirement.is_completed = combat_bundle->has_skull_completed() || bundle_completed;
    status.combat_requirements.push_back(skull_requirement);
}
