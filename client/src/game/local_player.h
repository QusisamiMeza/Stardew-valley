#ifndef LOCAL_PLAYER_H
#define LOCAL_PLAYER_H

#include <cstdint>
#include <optional>

#include "messages/player_snapshot.h"
#include "messages/world_snapshot.h"

class LocalPlayer {
public:
    explicit LocalPlayer(uint32_t id);

    // Id del jugador de este cliente
    uint32_t id() const;

    // true si player_id es el de este cliente
    bool is(uint32_t player_id) const;

    // nullopt si el snapshot no lo incluye
    std::optional<PlayerSnapshot> find_in(const WorldSnapshot& snapshot) const;

private:
    uint32_t player_id;
};

#endif  // LOCAL_PLAYER_H
