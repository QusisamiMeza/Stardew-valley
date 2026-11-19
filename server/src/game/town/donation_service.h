#ifndef DONATION_SERVICE_H
#define DONATION_SERVICE_H

#include <cstdint>

#include "bundle.h"

class Map;
class Player;
class Zone;

class DonationService {
public:
    DonationService() = default;

    uint32_t donate_item(const Map& world_map, CommunityRewardContext& reward_context,
                         uint32_t player_id, BundleType bundle, ItemType item,
                         uint32_t quantity) const;

    uint32_t donate_gold(const Map& world_map, CommunityRewardContext& reward_context,
                         uint32_t player_id, uint32_t amount) const;

private:
    const Zone* zone_of(const Map& world_map, const Player& player_ref) const;
};

#endif  // DONATION_SERVICE_H
