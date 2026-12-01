#include "community_center.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

CommunityCenter::CommunityCenter(): rooms(), bundles_by_type(), rooms_by_type(), kill_handlers() {
    initialize_rooms();
    initialize_kill_handlers();
}

void CommunityCenter::initialize_kill_handlers() {
    kill_handlers[EnemyType::SKELETON] = [](CombatBundle& bundle, const DeathEvent& event) {
        bundle.register_skeleton_kill(event.player_id, static_cast<uint8_t>(event.room_level));
    };
    kill_handlers[EnemyType::ORC] = [](CombatBundle& bundle, const DeathEvent& event) {
        bundle.register_orc_kill(event.player_id, event.spawn_group_id);
    };
    kill_handlers[EnemyType::MALE_VAMPIRE] = [](CombatBundle& bundle, const DeathEvent& event) {
        bundle.register_vampire_kill(event.player_id, event.spawn_group_id);
    };
    kill_handlers[EnemyType::FEMALE_VAMPIRE] = [](CombatBundle& bundle, const DeathEvent& event) {
        bundle.register_vampire_kill(event.player_id, event.spawn_group_id);
    };
}

void CommunityCenter::initialize_rooms() {
    rooms.reserve(4);

    CommunityRoom pantry(CommunityRoomType::PANTRY, "Despensa");
    pantry.add_bundle(std::make_unique<CropsBundle>());
    pantry.add_bundle(std::make_unique<AnimalProductsBundle>());
    rooms.push_back(std::move(pantry));

    CommunityRoom boiler_room(CommunityRoomType::BOILER_ROOM, "Sala de calderas");
    boiler_room.add_bundle(std::make_unique<MetalsBundle>());
    rooms.push_back(std::move(boiler_room));

    CommunityRoom crafts_room(CommunityRoomType::CRAFTS_ROOM, "Tablon de aventuras");
    crafts_room.add_bundle(std::make_unique<CombatBundle>());
    rooms.push_back(std::move(crafts_room));

    CommunityRoom vault(CommunityRoomType::VAULT, "Boveda");
    vault.add_bundle(std::make_unique<MoneyBundle>());
    rooms.push_back(std::move(vault));

    for (std::size_t index = 0; index < rooms.size(); ++index) {
        CommunityRoom& room = rooms[index];
        rooms_by_type[room.get_type()] = &room;
        for (const std::unique_ptr<Bundle>& bundle: room.get_bundles()) {
            if (bundle != nullptr) {
                bundles_by_type[bundle->get_type()] = bundle.get();
            }
        }
    }
}

bool CommunityCenter::is_completed() const {
    if (rooms.empty()) {
        return false;
    }
    // cppcheck-suppress useStlAlgorithm
    for (const CommunityRoom& room: rooms) {
        if (!room.is_completed()) {
            return false;
        }
    }
    return true;
}

Bundle* CommunityCenter::find_bundle(BundleType type) {
    auto iterator = bundles_by_type.find(type);
    if (iterator == bundles_by_type.end()) {
        return nullptr;
    }
    return iterator->second;
}

const Bundle* CommunityCenter::find_bundle(BundleType type) const {
    auto iterator = bundles_by_type.find(type);
    if (iterator == bundles_by_type.end()) {
        return nullptr;
    }
    return iterator->second;
}

CommunityRoom* CommunityCenter::find_room(CommunityRoomType type) {
    auto iterator = rooms_by_type.find(type);
    if (iterator == rooms_by_type.end()) {
        return nullptr;
    }
    return iterator->second;
}

const CommunityRoom* CommunityCenter::find_room(CommunityRoomType type) const {
    auto iterator = rooms_by_type.find(type);
    if (iterator == rooms_by_type.end()) {
        return nullptr;
    }
    return iterator->second;
}

const std::vector<CommunityRoom>& CommunityCenter::get_rooms() const { return rooms; }

std::vector<BundleSave> CommunityCenter::save_bundles() const {
    std::vector<BundleSave> saves;
    saves.reserve(bundles_by_type.size());

    for (const auto& [type, bundle]: bundles_by_type) {
        if (bundle == nullptr) {
            continue;
        }
        BundleSave save;
        bundle->write_progress(save);
        saves.push_back(std::move(save));
    }

    std::sort(saves.begin(), saves.end(), [](const BundleSave& left, const BundleSave& right) {
        return static_cast<uint8_t>(left.type) < static_cast<uint8_t>(right.type);
    });
    return saves;
}

void CommunityCenter::restore_bundles(const std::vector<BundleSave>& bundles) {
    for (const BundleSave& save: bundles) {
        const auto iterator = bundles_by_type.find(save.type);
        if (iterator == bundles_by_type.end() || iterator->second == nullptr) {
            continue;
        }
        iterator->second->read_progress(save);
    }
}

uint32_t CommunityCenter::remaining_item_quantity(BundleType bundle_type, ItemType item_type,
                                                  Quality quality) const {
    const Bundle* bundle = find_bundle(bundle_type);
    const auto* item_bundle = dynamic_cast<const ItemBundle*>(bundle);
    if (item_bundle == nullptr) {
        return 0;
    }
    return item_bundle->remaining_quantity(item_type, quality);
}

uint32_t CommunityCenter::remaining_gold() const {
    const Bundle* bundle = find_bundle(BundleType::MONEY);
    const auto* money_bundle = dynamic_cast<const MoneyBundle*>(bundle);
    if (money_bundle == nullptr) {
        return 0;
    }
    return money_bundle->remaining_gold();
}

bool CommunityCenter::donate_item(BundleType bundle_type, ItemType item_type, uint32_t quantity,
                                  Quality quality, CommunityRewardContext& context) {
    auto iterator = bundles_by_type.find(bundle_type);
    if (iterator == bundles_by_type.end()) {
        return false;
    }

    ItemBundle* item_bundle = dynamic_cast<ItemBundle*>(iterator->second);
    if (item_bundle == nullptr) {
        return false;
    }

    const bool donated = item_bundle->donate_item(item_type, quantity, quality);
    if (!donated) {
        return false;
    }

    if (item_bundle->is_completed()) {
        item_bundle->apply_reward(context);
    }
    return true;
}

bool CommunityCenter::donate_gold(uint32_t amount, CommunityRewardContext& context) {
    auto iterator = bundles_by_type.find(BundleType::MONEY);
    if (iterator == bundles_by_type.end()) {
        return false;
    }

    MoneyBundle* money_bundle = dynamic_cast<MoneyBundle*>(iterator->second);
    if (money_bundle == nullptr) {
        return false;
    }

    const bool donated = money_bundle->donate_gold(amount);
    if (!donated) {
        return false;
    }

    if (money_bundle->is_completed()) {
        money_bundle->apply_reward(context);
    }
    return true;
}

bool CommunityCenter::register_enemy_kill(const DeathEvent& death,
                                          CommunityRewardContext& context) {
    Bundle* bundle = find_bundle(BundleType::COMBAT);
    CombatBundle* combat_bundle = dynamic_cast<CombatBundle*>(bundle);
    if (combat_bundle == nullptr || combat_bundle->is_completed()) {
        return false;
    }

    const auto handler_it = kill_handlers.find(death.type);
    if (handler_it == kill_handlers.end()) {
        return false;
    }

    const bool skeletons_before = combat_bundle->has_skeletons_completed();
    const bool vampires_before = combat_bundle->has_vampires_completed();
    const bool orcs_before = combat_bundle->has_orcs_completed();
    const bool skull_before = combat_bundle->has_skull_completed();

    handler_it->second(*combat_bundle, death);
    if (combat_bundle->is_completed()) {
        combat_bundle->apply_reward(context);
        return true;
    }

    return skeletons_before != combat_bundle->has_skeletons_completed() ||
           vampires_before != combat_bundle->has_vampires_completed() ||
           orcs_before != combat_bundle->has_orcs_completed() ||
           skull_before != combat_bundle->has_skull_completed();
}

bool CommunityCenter::register_skull_survived(uint32_t player_id, CommunityRewardContext& context) {
    Bundle* bundle = find_bundle(BundleType::COMBAT);
    CombatBundle* combat_bundle = dynamic_cast<CombatBundle*>(bundle);
    if (combat_bundle == nullptr || combat_bundle->is_completed()) {
        return false;
    }

    const bool skull_before = combat_bundle->has_skull_completed();
    combat_bundle->register_skull_survived(player_id);
    if (combat_bundle->is_completed()) {
        combat_bundle->apply_reward(context);
        return true;
    }

    return skull_before != combat_bundle->has_skull_completed();
}

void CommunityCenter::complete_bundle(BundleType bundle_type, CommunityRewardContext& context) {
    auto iterator = bundles_by_type.find(bundle_type);
    if (iterator == bundles_by_type.end()) {
        return;
    }

    Bundle* bundle = iterator->second;
    if (bundle == nullptr) {
        return;
    }

    bundle->force_complete();
    bundle->apply_reward(context);
}

void CommunityCenter::complete_all_bundles(CommunityRewardContext& context) {
    for (auto& pair: bundles_by_type) {
        Bundle* bundle = pair.second;
        if (bundle == nullptr) {
            continue;
        }
        bundle->force_complete();
        bundle->apply_reward(context);
    }
}
