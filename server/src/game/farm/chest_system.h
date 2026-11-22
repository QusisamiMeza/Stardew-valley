#ifndef CHEST_SYSTEM_H
#define CHEST_SYSTEM_H

#include <cstdint>

#include "../../../../common/map/map.h"
#include "../player.h"
#include "../player_registry.h"
#include "../utils/tile_pos.h"

#include "farm.h"

// Colocar cofres y mover objetos entre un cofre y el inventario. Sin estado:
// recibe la Farm, el jugador y la zona por parametro. Todas validan antes de
// tocar nada, asi que una operacion rechazada no gasta ni pierde objetos.
//
// Los cofres van solo en la casa. La celda ya llega validada por el que llama
// (dentro de la zona y al alcance del jugador).
class ChestSystem {
public:
    // Coloca en la celda el cofre que el jugador tiene equipado y lo saca de su
    // inventario.
    bool place(Farm& farm, Player& player_ref, const PlayerRegistry& players, const Zone& zone,
               TilePos tile, uint16_t energy_cost) const;

    // Valida zona, celda libre, celda protegida y ausencia de cofres/decoraciones.
    // Si `players` no es nullptr, tambien verifica que ningun jugador toque la celda.
    bool can_place(const Farm& farm, const Zone& zone, TilePos tile,
                   const PlayerRegistry* players = nullptr) const;

    // Pasa al cofre de esa celda la pila de ese slot del jugador, o lo que
    // entre. Las herramientas no se guardan. False si no movio nada.
    bool deposit(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                 uint8_t player_slot) const;

    // Pasa al jugador la pila de ese slot del cofre de esa celda, o lo que
    // entre en su inventario. False si no movio nada.
    bool withdraw(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                  uint8_t chest_slot) const;
};

#endif  // CHEST_SYSTEM_H
