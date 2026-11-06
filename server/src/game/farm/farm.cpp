#include "farm.h"

#include <vector>

std::vector<FarmTileSave> Farm::to_save() const {
    std::vector<FarmTileSave> result;
    result.reserve(tilled_soil.size());
    for (const auto& [pos, soil]: tilled_soil) {
        FarmTileSave tile;
        tile.tile_x = pos.x;
        tile.tile_y = pos.y;
        tile.is_watered = soil.is_watered;
        tile.crop = soil.crop;
        tile.growth_stage = soil.growth_stage;
        result.push_back(tile);
    }
    return result;
}

void Farm::restore(const std::vector<FarmTileSave>& tiles) {
    tilled_soil.clear();
    for (const auto& tile: tiles) {
        TilePos pos(tile.tile_x, tile.tile_y);
        SoilTile soil;
        soil.is_watered = tile.is_watered;
        soil.crop = tile.crop;
        soil.growth_stage = tile.growth_stage;
        tilled_soil[pos] = soil;
    }
}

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

CropType Farm::crop_at(TilePos tile) const {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return CropType::NONE;
    }
    return it->second.crop;
}

void Farm::plant(TilePos tile, CropType crop) {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end() || it->second.crop != CropType::NONE) {
        return;
    }
    it->second.crop = crop;
    it->second.growth_stage = 0;
}

const std::map<TilePos, SoilTile>& Farm::soil() const { return tilled_soil; }
