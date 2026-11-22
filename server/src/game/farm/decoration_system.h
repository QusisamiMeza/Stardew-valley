#ifndef DECORATION_SYSTEM_H
#define DECORATION_SYSTEM_H

#include <cstdint>

#include "../../../../common/map/zone.h"
#include "../../../../common/protocol/protocol_enums.h"
#include "../player.h"
#include "../player_registry.h"
#include "../utils/tile_pos.h"

#include "decoration.h"
#include "farm.h"

// Coloca y levanta decoraciones en cabaña, patio (granja) o granero respetando
// zona, superficie (piso o pared) y huella multi-tile. Sin estado: valida todo
// antes de modificar el mundo o el inventario.
class DecorationSystem {
public:
    bool place(Farm& farm, Player& player_ref, const PlayerRegistry& players, const Zone& zone,
               TilePos anchor, ItemType item) const;

    // Levanta la decoracion que cubra `tile` (cualquier celda de su huella) y
    // la devuelve al inventario del jugador con calidad 0.
    bool pickup(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile) const;

    // Valida zona, limites, superficie, celdas protegidas y ocupacion para
    // colocar `data` en `anchor`. Si `players` no es nullptr, tambien verifica
    // que ningun jugador toque la huella de un mueble solido.
    bool can_place(const Farm& farm, const Zone& zone, TilePos anchor, const DecorationData& data,
                   const PlayerRegistry* players = nullptr) const;

private:
    bool can_place_floor_cell(const Farm& farm, const PlayerRegistry* players, const Zone& zone,
                              TilePos cell, PlacementSurface surface, bool solid) const;
    bool can_place_wall_cell(const Farm& farm, const Zone& zone, TilePos cell) const;
};

#endif  // DECORATION_SYSTEM_H
