#ifndef CHEAT_MANAGER_H
#define CHEAT_MANAGER_H

#include <cstdint>
#include <functional>
#include <unordered_map>

#include "../../../common/protocol/messages/cheat.h"
#include "../../../common/protocol/protocol_enums.h"

class World;

using CheatHandler = std::function<void(uint32_t client_id, int32_t value)>;

class CheatManager {
public:
    explicit CheatManager(World& world);

    void handle(uint32_t client_id, const Cheat& cheat);

    CheatManager(const CheatManager&) = delete;
    CheatManager& operator=(const CheatManager&) = delete;

private:
    World& world;
    std::unordered_map<CheatType, CheatHandler> handlers;

    void register_handlers();

    void handle_set_health(uint32_t client_id, int32_t value);
    void handle_set_energy(uint32_t client_id, int32_t value);
    void handle_add_gold(uint32_t client_id, int32_t value);
    void handle_water_all_crops(uint32_t client_id, int32_t value);
    void handle_feed_all_animals(uint32_t client_id, int32_t value);
    void handle_complete_bundle(uint32_t client_id, int32_t value);
    void handle_complete_all_bundles(uint32_t client_id, int32_t value);
    void handle_advance_dungeon_level(uint32_t client_id, int32_t value);

    // Lleva un valor no negativo del cheat al rango de vida/energia permitido.
    uint16_t clamp_vitality(int32_t value) const;
};

#endif  // CHEAT_MANAGER_H
