#ifndef PLAYER_SPAWN_SERVICE_H
#define PLAYER_SPAWN_SERVICE_H

#include <cstdint>
#include <random>
#include <string>

#include "../../../common/game_types.h"

struct GameConfig;
class Map;
class PlayerRegistry;
class PlayerWakeService;
struct PlayerSave;

class PlayerSpawnService {
public:
    PlayerSpawnService() = default;

    // El jugador nuevo arranca en la granja con sus herramientas, semillas y
    // su cama sin colocar.
    bool add_player(PlayerRegistry& players, const Map& world_map, std::mt19937& gen,
                    const GameConfig& config, const PlayerWakeService& wake_service, uint32_t id,
                    const std::string& name, PlayerAppearance appearance,
                    std::string username) const;

    bool add_player_from_save(PlayerRegistry& players, const Map& world_map,
                              const GameConfig& config, const PlayerWakeService& wake_service,
                              uint32_t id, const PlayerSave& save) const;
};

#endif  // PLAYER_SPAWN_SERVICE_H
