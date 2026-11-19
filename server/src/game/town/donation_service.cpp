#include "donation_service.h"

#include <algorithm>

#include "../../../../common/map/map.h"
#include "../player.h"
#include "../player_registry.h"

#include "town.h"

const Zone* DonationService::zone_of(const Map& world_map, const Player& player_ref) const {
    return world_map.find_zone(player_ref.zone_id());
}

uint32_t DonationService::donate_item(const Map& world_map, CommunityRewardContext& reward_context,
                                      uint32_t player_id, BundleType bundle, ItemType item,
                                      uint32_t quantity) const {
    Player* current_player = reward_context.players.find(player_id);
    if (current_player == nullptr) {
        return 0;
    }

    const Zone* current_zone = zone_of(world_map, *current_player);
    if (current_zone == nullptr || current_zone->type() != ZoneType::COMMUNITY_CENTER) {
        return 0;
    }

    if (quantity == 0) {
        return 0;
    }

    Quality min_quality = Quality::BASE;
    if (bundle == BundleType::CROPS) {
        min_quality = Quality::AMAZING;
    }

    CommunityCenter& center = reward_context.town.get_community_center();
    const uint32_t accepted =
            std::min(quantity, center.remaining_item_quantity(bundle, item, min_quality));
    if (accepted == 0 || current_player->count_item(item, min_quality) < accepted) {
        return 0;
    }

    const bool success = center.donate_item(bundle, item, accepted, min_quality, reward_context);
    if (!success) {
        return 0;
    }

    current_player->remove_item(item, accepted, min_quality);
    return accepted;
}

uint32_t DonationService::donate_gold(const Map& world_map, CommunityRewardContext& reward_context,
                                      uint32_t player_id, uint32_t amount) const {
    Player* current_player = reward_context.players.find(player_id);
    if (current_player == nullptr) {
        return 0;
    }

    const Zone* current_zone = zone_of(world_map, *current_player);
    if (current_zone == nullptr || current_zone->type() != ZoneType::COMMUNITY_CENTER) {
        return 0;
    }

    if (amount == 0) {
        return 0;
    }

    CommunityCenter& center = reward_context.town.get_community_center();
    const uint32_t accepted = std::min(amount, center.remaining_gold());
    if (accepted == 0 || current_player->get_gold() < accepted) {
        return 0;
    }

    const bool success = center.donate_gold(accepted, reward_context);
    if (!success) {
        return 0;
    }

    current_player->remove_gold(accepted);
    return accepted;
}
