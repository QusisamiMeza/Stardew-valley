#ifndef NPC_INTERACTION_SERVICE_H
#define NPC_INTERACTION_SERVICE_H

#include <cstdint>
#include <string>

class Map;
class Merchant;
class Player;
class PlayerRegistry;
class Town;
class Zone;
struct EntitySpawn;

class NpcInteractionService {
public:
    NpcInteractionService() = default;

    const EntitySpawn* find_npc_in_reach(const Map& world_map, const PlayerRegistry& players,
                                         uint32_t player_id, const std::string& label,
                                         float reach) const;

    bool are_players_in_reach(const PlayerRegistry& players, uint32_t player_a_id,
                              uint32_t player_b_id, float reach) const;

    Merchant* find_merchant_in_reach(const Map& world_map, const PlayerRegistry& players,
                                     Town& town, uint32_t player_id, float reach) const;

    bool is_interaction_in_reach(const Map& world_map, const PlayerRegistry& players,
                                 uint32_t player_id, float target_x, float target_y,
                                 float reach) const;

    Merchant* find_merchant_at(const Map& world_map, const PlayerRegistry& players, Town& town,
                               uint32_t player_id, float target_x, float target_y,
                               float reach) const;

private:
    const EntitySpawn* find_closest_npc_in_reach(const Player& player, const Zone& zone,
                                                 float reach) const;
};

#endif  // NPC_INTERACTION_SERVICE_H
