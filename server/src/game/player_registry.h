#ifndef PLAYER_REGISTRY_H
#define PLAYER_REGISTRY_H

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../common/protocol/messages/world_snapshot.h"
#include "persistence/game_save.h"

#include "player.h"

// Contenedor de los jugadores de una partida. Es estado puro: no guarda
// referencias al mapa ni a otros subsistemas, por lo que puede moverse junto
// con el World sin dejar punteros colgando.
class PlayerRegistry {
public:
    PlayerRegistry() = default;

    bool add(Player player);
    void remove(uint32_t id);

    bool contains(uint32_t id) const;
    bool has_name(const std::string& name) const;
    std::optional<uint32_t> id_by_name(const std::string& name) const;
    std::size_t size() const;
    bool empty() const;

    const Player* find(uint32_t id) const;
    Player* find(uint32_t id);

    std::unordered_map<uint32_t, Player>& all();
    const std::unordered_map<uint32_t, Player>& all() const;

    std::vector<PlayerSave> to_saves() const;
    void fill_snapshot(WorldSnapshot& out) const;

    // Agrega el cuerpo de cada jugador a out, para usarlos como obstaculos.
    void collect_bodies(std::vector<const Body*>& out) const;

    // Zonas donde hay al menos un jugador, consciente o no.
    std::set<uint16_t> occupied_zones() const;

    PlayerRegistry(const PlayerRegistry&) = delete;
    PlayerRegistry& operator=(const PlayerRegistry&) = delete;
    PlayerRegistry(PlayerRegistry&&) = default;
    PlayerRegistry& operator=(PlayerRegistry&&) = default;

private:
    std::unordered_map<uint32_t, Player> players;
};

#endif  // PLAYER_REGISTRY_H
