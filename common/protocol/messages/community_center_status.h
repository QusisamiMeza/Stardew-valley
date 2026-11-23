#ifndef COMMUNITY_CENTER_STATUS_H
#define COMMUNITY_CENTER_STATUS_H

#include <cstdint>
#include <vector>

#include "../protocol_enums.h"

struct BundleItemStatus {
    ItemType item_type = ItemType::NONE;
    Quality minimum_quality = Quality::BASE;
    uint32_t required_quantity = 0;
    uint32_t donated_quantity = 0;
    uint32_t remaining_quantity = 0;
};

struct CombatRequirementStatus {
    EnemyType enemy_type = EnemyType::SKELETON;
    bool is_completed = false;
};

struct BundleStatus {
    BundleType type = BundleType::CROPS;
    bool is_completed = false;
    std::vector<BundleItemStatus> items;
    uint32_t required_gold = 0;
    uint32_t donated_gold = 0;
    uint32_t remaining_gold = 0;
    std::vector<CombatRequirementStatus> combat_requirements;
};

struct CommunityCenterStatus {
    bool is_completed = false;
    std::vector<BundleStatus> bundles;
};

#endif  // COMMUNITY_CENTER_STATUS_H
