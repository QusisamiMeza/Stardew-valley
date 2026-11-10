#ifndef TARGET_H
#define TARGET_H

#include <variant>

#include "../../../../common/map/map.h"
#include "../farm/farm.h"

#include "tile_pos.h"

// Celda vacia, o con algo que no se puede usar. El dispatch no hace nada,
// pero la alternativa existe para que el std::visit tenga que contemplarla.
struct NoTarget {};

struct CropTarget {
    TilePos tile;
};

struct AnimalTarget {
    TilePos tile;
};

struct NpcTarget {
    const EntitySpawn* npc = nullptr;
};

// Para ActionType::INTERACT, el target puede ser un cultivo, un animal o un NPC.
using InteractTarget = std::variant<NoTarget, CropTarget, AnimalTarget, NpcTarget>;

// Clasifica que hay en la celda que pidio el cliente, para que el dispatch de INTERACT llame al
// handler correcto. Si la celda no tiene nada que usar, devuelve NoTarget.
InteractTarget resolve_interact_target(const Zone& zone, const Farm& farm, TilePos tile);

#endif  // TARGET_H
