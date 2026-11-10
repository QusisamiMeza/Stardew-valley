#include "farm.h"

#include <algorithm>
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
        tile.late_waterings = soil.late_waterings;
        tile.days_ready = soil.days_ready;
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
        soil.late_waterings = tile.late_waterings;
        soil.days_ready = tile.days_ready;
        tilled_soil[pos] = soil;
    }
}

std::vector<AnimalSave> Farm::animals_to_save() const {
    std::vector<AnimalSave> result;
    result.reserve(animals.size());
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        const TilePos p = animal.get_position();
        result.push_back(AnimalSave{animal.get_type(), animal.get_days_since_product(),
                                    static_cast<float>(p.x), static_cast<float>(p.y)});
    }
    return result;
}

void Farm::restore_animals(const std::vector<AnimalSave>& saved_animals) {
    animals.clear();
    for (const AnimalSave& saved: saved_animals) {
        if (animal_data(saved.type) == nullptr) {
            continue;
        }
        TilePos pos(tile_coord(saved.pos_x), tile_coord(saved.pos_y));
        if (pos.x == 0 && pos.y == 0) {
            pos = default_spawn_position(saved.type, animals.size());
        }
        animals.emplace_back(saved.type, pos, saved.days_since_product);
    }
}

TilePos Farm::default_spawn_position(AnimalType type, std::size_t index) const {
    const uint16_t offset = static_cast<uint16_t>(index);
    const std::map<AnimalType, TilePos> base_positions = {
            {AnimalType::COW, TilePos(8, 7)},
            {AnimalType::HEN, TilePos(7, 8)},
    };
    const auto it = base_positions.find(type);
    if (it != base_positions.end()) {
        return TilePos{static_cast<uint16_t>(it->second.x + offset), it->second.y};
    }
    return TilePos(0, 0);
}

bool Farm::add_animal(AnimalType type) {
    if (animal_capacity(type) == 0) {
        return false;
    }
    const TilePos pos = default_spawn_position(type, animal_count(type));
    return add_animal(type, pos);
}

bool Farm::add_animal(AnimalType type, TilePos pos) {
    if (animal_capacity(type) == 0) {
        return false;
    }

    if (animal_at(pos) != nullptr) {
        return false;
    }

    animals.emplace_back(type, pos);
    return true;
}

bool Farm::remove_animal(AnimalType type) {
    for (auto it = animals.begin(); it != animals.end(); ++it) {
        // cppcheck-suppress useStlAlgorithm
        if (it->get_type() == type) {
            animals.erase(it);
            return true;
        }
    }
    return false;
}

std::size_t Farm::animal_count(AnimalType type) const {
    return static_cast<std::size_t>(
            std::count_if(animals.begin(), animals.end(),
                          [type](const Animal& animal) { return animal.get_type() == type; }));
}

std::size_t Farm::ready_animal_count(AnimalType type) const {
    return static_cast<std::size_t>(
            std::count_if(animals.begin(), animals.end(), [type](const Animal& animal) {
                return animal.get_type() == type && animal.is_ready();
            }));
}

std::size_t Farm::collect_ready(AnimalType type, std::size_t quantity) {
    std::size_t collected = 0;
    for (Animal& animal: animals) {
        if (collected >= quantity) {
            break;
        }
        if (animal.get_type() != type || !animal.is_ready()) {
            continue;
        }
        if (animal.collect() != ItemType::NONE) {
            ++collected;
        }
    }
    return collected;
}

std::size_t Farm::animal_capacity(AnimalType type) const {
    const AnimalData* data = animal_data(type);
    if (data == nullptr) {
        return 0;
    }
    const std::size_t maximum = data->max_per_farm;
    const std::size_t count = animal_count(type);
    return count >= maximum ? 0 : maximum - count;
}

const std::vector<Animal>& Farm::get_animals() const { return animals; }

std::vector<Animal*> Farm::find_animals_in_reach(Position player_pos, float reach) {
    std::vector<Animal*> nearby;
    const float square_reach = reach * reach;
    for (Animal& animal: animals) {
        const TilePos animal_pos = animal.get_position();
        // Al centro de la celda del animal, la misma vara que usa
        // interaction::is_in_reach para las celdas y la que usaban estas
        // cuentas cuando el animal guardaba un Position centrado.
        const float dx = player_pos.x - (static_cast<float>(animal_pos.x) + 0.5f);
        const float dy = player_pos.y - (static_cast<float>(animal_pos.y) + 0.5f);
        const float square_dist = (dx * dx) + (dy * dy);
        if (square_dist <= square_reach) {
            nearby.push_back(&animal);
        }
    }
    return nearby;
}

std::vector<const Animal*> Farm::find_animals_in_reach(Position player_pos, float reach) const {
    std::vector<const Animal*> nearby;
    const float square_reach = reach * reach;
    for (const Animal& animal: animals) {
        const TilePos animal_pos = animal.get_position();
        const float dx = player_pos.x - (static_cast<float>(animal_pos.x) + 0.5f);
        const float dy = player_pos.y - (static_cast<float>(animal_pos.y) + 0.5f);
        const float square_dist = (dx * dx) + (dy * dy);
        if (square_dist <= square_reach) {
            nearby.push_back(&animal);
        }
    }
    return nearby;
}

AnimalDayReport Farm::advance_animals_day() {
    AnimalDayReport report;
    for (Animal& animal: animals) {
        animal.advance_day();
        if (!animal.is_ready()) {
            continue;
        }
        if (animal.get_type() == AnimalType::COW) {
            ++report.ready_cows;
        } else if (animal.get_type() == AnimalType::HEN) {
            ++report.ready_hens;
        }
    }
    return report;
}

const Animal* Farm::animal_at(TilePos tile) const {
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        if (animal.get_position() == tile) {
            return &animal;
        }
    }
    return nullptr;
}

Animal* Farm::animal_at(TilePos tile) {
    for (Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        if (animal.get_position() == tile) {
            return &animal;
        }
    }
    return nullptr;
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

Quality Farm::product_quality_at(TilePos tile, uint8_t luck_roll) const {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return Quality::BASE;
    }
    return it->second.product_quality(luck_roll);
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
    out.animals.reserve(animals.size());
    for (std::size_t i = 0; i < animals.size(); ++i) {
        const Animal& animal = animals[i];
        const Position pos = animal.get_position();
        out.animals.push_back(AnimalSnapshot{
                .animal_id = static_cast<uint32_t>(i + 1),
                .type = animal.get_type(),
                .pos_x = pos.x,
                .pos_y = pos.y,
                .is_ready = animal.is_ready(),
        });
    }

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
