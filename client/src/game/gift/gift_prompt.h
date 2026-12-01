#ifndef GIFT_PROMPT_H
#define GIFT_PROMPT_H

#include <cstdint>
#include <optional>
#include <vector>

#include "game_types.h"

class GiftPrompt {
public:
    // Entra en modo regalo para el jugador target_id
    void open(uint32_t target_id);
    // Sale del modo regalo
    void close();
    // true mientras se elige que regalar
    bool is_active() const;
    // Jugador que recibe el regalo, nullopt fuera del modo regalo
    std::optional<uint32_t> target() const;
    // Cierra si el destinatario ya no esta en la zona, true si cerro
    bool close_if_target_left(const std::vector<PlayerSnapshot>& players, uint16_t zone_id);

private:
    std::optional<uint32_t> target_id;
};

#endif  // GIFT_PROMPT_H
