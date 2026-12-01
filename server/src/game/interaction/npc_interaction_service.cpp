#include "npc_interaction_service.h"

#include <optional>

#include "../../../../common/map/map.h"
#include "../player.h"
#include "../player_registry.h"
#include "../town/town.h"
#include "../utils/interaction.h"

const EntitySpawn* NpcInteractionService::find_npc_in_reach(const Map& world_map,
                                                            const PlayerRegistry& players,
                                                            uint32_t player_id,
                                                            const std::string& label,
                                                            float reach) const {
    const Player* player = players.find(player_id);
    if (player == nullptr) {
        return nullptr;
    }

    const Zone* zone = world_map.find_zone(player->zone_id());
    if (zone == nullptr) {
        return nullptr;
    }

    const EntitySpawn* npc = zone->find_entity_by_label(EntityKind::NPC, label);
    if (npc == nullptr) {
        return nullptr;
    }

    const Position player_pos = player->position();
    const float dx = player_pos.x - npc->x;
    const float dy = player_pos.y - npc->y;
    const float square_distance = (dx * dx) + (dy * dy);
    const float square_reach = reach * reach;

    if (square_distance <= square_reach) {
        return npc;
    }

    return nullptr;
}

bool NpcInteractionService::are_players_in_reach(const PlayerRegistry& players,
                                                 uint32_t player_a_id, uint32_t player_b_id,
                                                 float reach) const {
    const Player* player_a = players.find(player_a_id);
    if (player_a == nullptr) {
        return false;
    }

    const Player* player_b = players.find(player_b_id);
    if (player_b == nullptr) {
        return false;
    }

    if (player_a->zone_id() != player_b->zone_id()) {
        return false;
    }

    const Position pos_a = player_a->position();
    const Position pos_b = player_b->position();
    const float dx = pos_a.x - pos_b.x;
    const float dy = pos_a.y - pos_b.y;
    const float square_distance = (dx * dx) + (dy * dy);
    const float square_reach = reach * reach;

    return square_distance <= square_reach;
}

const EntitySpawn* NpcInteractionService::find_closest_npc_in_reach(const Player& player,
                                                                    const Zone& zone,
                                                                    float reach) const {
    const Position player_pos = player.position();
    const float square_reach = reach * reach;
    const EntitySpawn* closest_npc = nullptr;
    float closest_square_distance = square_reach + 1.0f;

    for (const auto& entity: zone.entities()) {
        if (entity.kind != EntityKind::NPC) {
            continue;
        }

        const float dx = player_pos.x - entity.x;
        const float dy = player_pos.y - entity.y;
        const float square_distance = (dx * dx) + (dy * dy);

        if (square_distance <= square_reach && square_distance < closest_square_distance) {
            closest_square_distance = square_distance;
            closest_npc = &entity;
        }
    }

    return closest_npc;
}

Merchant* NpcInteractionService::find_merchant_in_reach(const Map& world_map,
                                                        const PlayerRegistry& players, Town& town,
                                                        uint32_t player_id, float reach) const {
    const Player* player = players.find(player_id);
    if (player == nullptr) {
        return nullptr;
    }

    const Zone* zone = world_map.find_zone(player->zone_id());
    if (zone == nullptr) {
        return nullptr;
    }

    const EntitySpawn* npc = find_closest_npc_in_reach(*player, *zone, reach);
    if (npc == nullptr) {
        return nullptr;
    }

    return town.find_merchant(npc->label);
}

bool NpcInteractionService::is_interaction_in_reach(const Map& world_map,
                                                    const PlayerRegistry& players,
                                                    uint32_t player_id, float target_x,
                                                    float target_y, float reach) const {
    const Player* player = players.find(player_id);
    if (player == nullptr) {
        return false;
    }

    const Zone* zone = world_map.find_zone(player->zone_id());
    if (zone == nullptr) {
        return false;
    }

    return interaction::requested_tile(*zone, *player, target_x, target_y, reach).has_value();
}

Merchant* NpcInteractionService::find_merchant_at(const Map& world_map,
                                                  const PlayerRegistry& players, Town& town,
                                                  uint32_t player_id, float target_x,
                                                  float target_y, float reach) const {
    const Player* player = players.find(player_id);
    if (player == nullptr) {
        return nullptr;
    }

    const Zone* zone = world_map.find_zone(player->zone_id());
    if (zone == nullptr) {
        return nullptr;
    }

    const std::optional<TilePos> tile =
            interaction::requested_tile(*zone, *player, target_x, target_y, reach);
    if (!tile) {
        return nullptr;
    }

    const EntitySpawn* npc = zone->find_entity_at(EntityKind::NPC, tile->x, tile->y);
    if (npc == nullptr) {
        return nullptr;
    }

    return town.find_merchant(npc->label);
}
