#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

#include "../../../../common/protocol/protocol_enums.h"
#include "../dungeon/enemy/enemy.h"

#include "community_room.h"

class CommunityCenter {
public:
    CommunityCenter();

    bool is_completed() const;

    Bundle* find_bundle(BundleType type);
    const Bundle* find_bundle(BundleType type) const;

    CommunityRoom* find_room(CommunityRoomType type);
    const CommunityRoom* find_room(CommunityRoomType type) const;

    const std::vector<CommunityRoom>& get_rooms() const;

    // Persistencia del avance de todos los bundles.
    std::vector<BundleSave> save_bundles() const;
    void restore_bundles(const std::vector<BundleSave>& bundles);

    uint32_t remaining_item_quantity(BundleType bundle_type, ItemType item_type,
                                     Quality quality) const;

    uint32_t remaining_gold() const;

    bool donate_item(BundleType bundle_type, ItemType item_type, uint32_t quantity, Quality quality,
                     CommunityRewardContext& context);

    bool donate_gold(uint32_t amount, CommunityRewardContext& context);

    bool register_enemy_kill(const DeathEvent& death, CommunityRewardContext& context);
    bool register_skull_survived(uint32_t player_id, CommunityRewardContext& context);

    void complete_bundle(BundleType bundle_type, CommunityRewardContext& context);
    void complete_all_bundles(CommunityRewardContext& context);

    CommunityCenter(const CommunityCenter&) = delete;
    CommunityCenter& operator=(const CommunityCenter&) = delete;
    CommunityCenter(CommunityCenter&&) = default;
    CommunityCenter& operator=(CommunityCenter&&) = default;

private:
    using KillHandler = std::function<void(CombatBundle&, const DeathEvent&)>;

    std::vector<CommunityRoom> rooms;
    std::unordered_map<BundleType, Bundle*> bundles_by_type;
    std::unordered_map<CommunityRoomType, CommunityRoom*> rooms_by_type;
    std::unordered_map<EnemyType, KillHandler> kill_handlers;

    void initialize_rooms();
    void initialize_kill_handlers();
};

#endif  // COMMUNITY_CENTER_H
