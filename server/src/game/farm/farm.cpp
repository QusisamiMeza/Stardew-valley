#include "farm.h"

#include <algorithm>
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

std::vector<AnimalSave> Farm::animals_to_save() const {
    std::vector<AnimalSave> result;
    result.reserve(animals.size());
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(AnimalSave{animal.get_type(), animal.get_days_since_product()});
    }
    return result;
}

void Farm::restore_animals(const std::vector<AnimalSave>& saved_animals) {
    animals.clear();
    for (const AnimalSave& saved: saved_animals) {
        if (animal_data(saved.type) == nullptr) {
            continue;
        }
        animals.emplace_back(saved.type, saved.days_since_product);
    }
}

bool Farm::add_animal(AnimalType type) {
    if (animal_capacity(type) == 0) {
        return false;
    }
    animals.emplace_back(type);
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
