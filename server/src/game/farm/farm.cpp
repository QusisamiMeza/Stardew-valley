#include "farm.h"

#include <iostream>
#include <vector>

#include "crop.h"

std::vector<FarmTileSave> Farm::to_save() const {
    std::vector<FarmTileSave> result;
    result.reserve(tilled_soil.size());
    for (const auto& [pos, soil]: tilled_soil) {
        FarmTileSave tile;
        tile.tile_x = pos.x;
        tile.tile_y = pos.y;
        tile.waterings_today = soil.waterings_today;
        tile.crop = soil.crop;
        tile.days_growing = soil.days_growing;
        result.push_back(tile);
    }
    return result;
}

void Farm::restore(const std::vector<FarmTileSave>& tiles) {
    tilled_soil.clear();
    for (const auto& tile: tiles) {
        TilePos pos(tile.tile_x, tile.tile_y);
        SoilTile soil;
        soil.crop = tile.crop;
        soil.days_growing = tile.days_growing;
        soil.waterings_today = tile.waterings_today;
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
    return it->second.is_watered();
}

bool Farm::is_ready_to_harvest(TilePos tile) const {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return false;
    }
    const CropData* data = crop_data(it->second.crop);
    return it->second.is_ready(data);
}

bool Farm::water(TilePos tile, uint16_t elapsed_minutes) {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return false;
    }

    return it->second.water(crop_data(it->second.crop), elapsed_minutes);
}

void Farm::water_all() {
    for (auto& entry: tilled_soil) {
        const CropData* data = crop_data(entry.second.crop);
        if (data == nullptr) {
            entry.second.waterings_today = 1;
            continue;
        }

        if (data->is_ready(entry.second.days_growing)) {
            continue;
        }

        entry.second.waterings_today = data->waterings_per_day;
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
    it->second.plant(crop);
}

void Farm::harvest(TilePos tile) {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return;
    }
    it->second.harvest(crop_data(it->second.crop));
}

void Farm::advance_day() {
    for (auto& [pos, soil]: tilled_soil) {
        const CropData* data = crop_data(soil.crop);
        if (!soil.advance_day(data) || data == nullptr) {
            continue;
        }

        // TODO: print temporal para seguir el crecimiento desde la consola del
        // server, hasta que el cliente dibuje las fases del cultivo. Se va
        // junto con el crop_name.
        std::cout << "La " << crop_name(soil.crop) << " de la celda (" << pos.x << ", " << pos.y
                  << ") crece: dia " << static_cast<int>(soil.days_growing) << "/"
                  << static_cast<int>(data->days_to_harvest) << " ("
                  << static_cast<int>(data->growth_percent(soil.days_growing)) << "%)";
        if (data->is_ready(soil.days_growing)) {
            std::cout << " - lista para cosechar";
        }
        std::cout << "\n";
    }
}

void Farm::fill_snapshot(WorldSnapshot& out, uint16_t elapsed_minutes) const {
    out.modified_tiles.reserve(tilled_soil.size());
    for (const auto& [tile, plot]: tilled_soil) {
        const CropData* data = crop_data(plot.crop);
        out.modified_tiles.push_back(TileCropSnapshot{
                .tile_x = tile.x,
                .tile_y = tile.y,
                .crop_type = plot.crop,
                .growth_percent = plot.growth_percent(data),
                .is_tilled = true,
                .is_watered = plot.is_watered(),
                .needs_water = data != nullptr && plot.needs_water(data, elapsed_minutes),
        });
    }
}

const std::map<TilePos, SoilTile>& Farm::soil() const { return tilled_soil; }
