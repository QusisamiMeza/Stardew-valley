#include "farm.h"

bool Farm::is_tilled(TilePos tile) const { return tilled_soil.count(tile) != 0; }

void Farm::till(TilePos tile) {
    // asi arar de nuevo no le borra el cultivo ni el riego.
    tilled_soil.try_emplace(tile);
}

bool Farm::is_watered(TilePos tile) const {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return false;
    }
    return it->second.is_watered;
}

void Farm::water(TilePos tile) {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return;
    }
    it->second.is_watered = true;
}

void Farm::water_all() {
    for (auto& entry: tilled_soil) {
        entry.second.is_watered = true;
    }
}

const std::map<TilePos, SoilTile>& Farm::soil() const { return tilled_soil; }
