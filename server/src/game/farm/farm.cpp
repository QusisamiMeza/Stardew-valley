#include "farm.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "map/zone.h"

#include "crop.h"

Farm::Farm(const CropTable& crops, const AnimalTable& animals):
        crop_catalog(crops), animal_catalog(animals) {}

const CropCatalog& Farm::get_crop_catalog() const { return crop_catalog; }

const AnimalCatalog& Farm::get_animal_catalog() const { return animal_catalog; }

std::vector<FarmTileSave> Farm::to_save() const {
    std::vector<FarmTileSave> result;
    result.reserve(tilled_soil.size());
    for (const auto& [pos, plot]: tilled_soil) {
        result.push_back(plot.to_save(pos));
    }
    return result;
}

void Farm::restore(const std::vector<FarmTileSave>& tiles) {
    tilled_soil.clear();
    for (const auto& tile: tiles) {
        const TilePos pos(tile.tile_x, tile.tile_y);
        tilled_soil[pos] = SoilTile::from_save(tile, crop_catalog);
    }
}

std::vector<AnimalSave> Farm::animals_to_save() const {
    std::vector<AnimalSave> result;
    result.reserve(animals.size());
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        const TilePos p = animal.get_position();
        result.push_back(AnimalSave{animal.get_type(), animal.get_days_since_product(),
                                    static_cast<float>(p.x), static_cast<float>(p.y),
                                    animal.get_zone_id()});
    }
    return result;
}

void Farm::configure_barn_zone(const Zone& barn_zone) {
    barn_zone_id = barn_zone.id();
    barn_walkable_tiles.clear();
    barn_spawn_candidates.clear();

    std::vector<TilePos> corral_candidates;
    for (uint16_t y = 0; y < barn_zone.height(); ++y) {
        for (uint16_t x = 0; x < barn_zone.width(); ++x) {
            if (barn_zone.is_solid_at(x, y) || barn_zone.is_occupied_at(x, y)) {
                continue;
            }
            if (barn_zone.find_entity_at(EntityKind::PORTAL, x, y) != nullptr) {
                continue;
            }

            const TilePos pos(x, y);
            barn_walkable_tiles.push_back(pos);

            if (!barn_zone.has_tile_at(x, y, TileLayer::BACKGROUND)) {
                continue;
            }
            const Tile& tile = barn_zone.tile_at(x, y, TileLayer::BACKGROUND);
            if (tile.asset_path.find("floor6") != std::string::npos ||
                tile.id.find("floor6") != std::string::npos) {
                corral_candidates.push_back(pos);
            }
        }
    }

    if (!corral_candidates.empty()) {
        uint16_t min_x = corral_candidates.front().x;
        uint16_t min_y = corral_candidates.front().y;
        for (const auto& pos: corral_candidates) {
            min_x = std::min(min_x, pos.x);
            min_y = std::min(min_y, pos.y);
        }

        barn_spawn_candidates = corral_candidates;
        cow_spawn_base = TilePos(min_x + 1, min_y + 2);
        hen_spawn_base = TilePos(min_x + 1, min_y + 4);
    } else {
        barn_spawn_candidates = barn_walkable_tiles;
        cow_spawn_base = TilePos(2, 2);
        hen_spawn_base = TilePos(2, 3);
    }

    if (barn_spawn_candidates.empty()) {
        return;
    }

    const auto candidate_exists = [this](TilePos tile) {
        // cppcheck-suppress useStlAlgorithm
        for (const TilePos& candidate: barn_spawn_candidates) {
            if (candidate == tile) {
                return true;
            }
        }
        return false;
    };

    if (!candidate_exists(cow_spawn_base)) {
        cow_spawn_base = barn_spawn_candidates.front();
    }
    if (!candidate_exists(hen_spawn_base)) {
        hen_spawn_base = barn_spawn_candidates.front();
    }
}

void Farm::restore_animals(const std::vector<AnimalSave>& saved_animals) {
    animals.clear();

    for (const AnimalSave& saved: saved_animals) {
        const AnimalData* data = animal_catalog.find(saved.type);
        if (data == nullptr) {
            continue;
        }

        const TilePos pos(tile_coord(saved.pos_x), tile_coord(saved.pos_y));

        if (barn_zone_id != 0) {
            if (saved.zone_id != barn_zone_id || !is_barn_walkable_tile(pos) ||
                animal_at(barn_zone_id, pos) != nullptr) {
                continue;
            }
            animals.emplace_back(*data, pos, saved.days_since_product, barn_zone_id);
        } else {
            if (animal_at(pos) != nullptr) {
                continue;
            }
            animals.emplace_back(*data, pos, saved.days_since_product, saved.zone_id);
        }
    }
}

TilePos Farm::default_spawn_position(AnimalType type, std::size_t index) const {
    if (type == AnimalType::COW) {
        const uint16_t x = static_cast<uint16_t>(cow_spawn_base.x + (index % 5));
        const uint16_t y = static_cast<uint16_t>(cow_spawn_base.y + (index / 5));
        return TilePos(x, y);
    }
    if (type == AnimalType::HEN) {
        const uint16_t x = static_cast<uint16_t>(hen_spawn_base.x + (index % 5));
        const uint16_t y = static_cast<uint16_t>(hen_spawn_base.y + (index / 5));
        return TilePos(x, y);
    }
    return TilePos(0, 0);
}

std::optional<TilePos> Farm::next_free_spawn_position(AnimalType type) const {
    if (animal_catalog.find(type) == nullptr) {
        return std::nullopt;
    }

    if (barn_zone_id == 0) {
        constexpr std::size_t MAX_FALLBACK_ATTEMPTS = 256;
        const std::size_t start = animal_count(type);
        for (std::size_t attempt = 0; attempt < MAX_FALLBACK_ATTEMPTS; ++attempt) {
            const TilePos candidate = default_spawn_position(type, start + attempt);
            if (animal_at(candidate) == nullptr) {
                return candidate;
            }
        }
        return std::nullopt;
    }

    if (barn_spawn_candidates.empty()) {
        return std::nullopt;
    }

    const TilePos base = type == AnimalType::COW ? cow_spawn_base : hen_spawn_base;
    const auto find_from = [this, &base](bool from_base) -> std::optional<TilePos> {
        for (const TilePos& candidate: barn_spawn_candidates) {
            const bool comes_after_base =
                    candidate.y > base.y || (candidate.y == base.y && candidate.x >= base.x);
            if (comes_after_base != from_base) {
                continue;
            }
            if (animal_at(candidate) == nullptr) {
                return candidate;
            }
        }
        return std::nullopt;
    };

    const std::optional<TilePos> after_base = find_from(true);
    if (after_base.has_value()) {
        return after_base;
    }
    return find_from(false);
}

bool Farm::is_barn_walkable_tile(TilePos tile) const {
    // cppcheck-suppress useStlAlgorithm
    for (const TilePos& candidate: barn_walkable_tiles) {
        if (candidate == tile) {
            return true;
        }
    }
    return false;
}

bool Farm::add_animal(AnimalType type) {
    if (animal_capacity(type) == 0) {
        return false;
    }

    const std::optional<TilePos> pos = next_free_spawn_position(type);
    if (!pos.has_value()) {
        return false;
    }
    return add_animal(type, *pos);
}

bool Farm::add_animal(AnimalType type, TilePos pos) {
    if (animal_capacity(type) == 0) {
        return false;
    }

    if (barn_zone_id != 0 && !is_barn_walkable_tile(pos)) {
        return false;
    }

    if (animal_at(pos) != nullptr) {
        return false;
    }

    // animal_capacity ya devolvio 0 si el tipo no esta en el catalogo.
    animals.emplace_back(*animal_catalog.find(type), pos, 0, barn_zone_id);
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
    std::size_t count = 0;
    for (const Animal& animal: animals) {
        if (animal.get_type() == type) {
            // cppcheck-suppress useStlAlgorithm
            ++count;
        }
    }
    return count;
}

std::size_t Farm::ready_animal_count(AnimalType type) const {
    std::size_t count = 0;
    for (const Animal& animal: animals) {
        if (animal.get_type() == type && animal.is_ready()) {
            // cppcheck-suppress useStlAlgorithm
            ++count;
        }
    }
    return count;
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
    const AnimalData* data = animal_catalog.find(type);
    if (data == nullptr) {
        return 0;
    }
    const std::size_t maximum = data->max_per_farm;
    const std::size_t count = animal_count(type);
    return count >= maximum ? 0 : maximum - count;
}

const std::vector<Animal>& Farm::get_animals() const { return animals; }

void Farm::collect_bodies(std::vector<const Body*>& out) const {
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        out.push_back(&animal.get_body());
    }

    for (const Chest& chest: placed_chests) {
        // cppcheck-suppress useStlAlgorithm
        out.push_back(&chest.get_body());
    }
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

bool Farm::has_animal_at(uint16_t zone_id, TilePos tile) const {
    return animal_at(zone_id, tile) != nullptr;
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

const Animal* Farm::animal_at(uint16_t zone_id, TilePos tile) const {
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        if (animal.get_zone_id() == zone_id && animal.get_position() == tile) {
            return &animal;
        }
    }
    return nullptr;
}

Animal* Farm::animal_at(uint16_t zone_id, TilePos tile) {
    for (Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        if (animal.get_zone_id() == zone_id && animal.get_position() == tile) {
            return &animal;
        }
    }
    return nullptr;
}

void Farm::feed_all_animals() {
    for (Animal& animal: animals) {
        animal.make_ready();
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
    return it->second.is_ready();
}

bool Farm::water(TilePos tile, uint16_t elapsed_minutes) {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return false;
    }

    return it->second.water(elapsed_minutes);
}

void Farm::water_all() {
    for (auto& [pos, plot]: tilled_soil) {
        plot.water_fully();
    }
}

CropType Farm::crop_at(TilePos tile) const {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return CropType::NONE;
    }
    return it->second.crop_type();
}

void Farm::plant(TilePos tile, CropType crop, uint16_t elapsed_minutes) {
    auto it = tilled_soil.find(tile);
    const CropData* data = crop_catalog.find(crop);
    if (it == tilled_soil.end() || it->second.has_crop() || data == nullptr) {
        return;
    }
    it->second.plant(*data, elapsed_minutes);
}

void Farm::harvest(TilePos tile) {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return;
    }
    it->second.harvest();
}

Quality Farm::product_quality_at(TilePos tile, uint8_t luck_roll) const {
    auto it = tilled_soil.find(tile);
    if (it == tilled_soil.end()) {
        return Quality::BASE;
    }
    return it->second.product_quality(luck_roll);
}

void Farm::advance_day() {
    for (auto& [pos, plot]: tilled_soil) {
        plot.advance_day();
    }
}

void Farm::fill_snapshot(WorldSnapshot& out, uint16_t elapsed_minutes) const {
    out.animals.reserve(animals.size());
    for (std::size_t i = 0; i < animals.size(); ++i) {
        const Animal& animal = animals[i];
        const TilePos pos = animal.get_position();
        out.animals.push_back(AnimalSnapshot{
                .animal_id = static_cast<uint32_t>(i + 1),
                .type = animal.get_type(),
                .pos_x = pos.x,
                .pos_y = pos.y,
                .is_ready = animal.is_ready(),
        });
    }

    // Los cofres colocados, para que el cliente los dibuje y sepa donde
    // clickear para abrirlos. Como los animales, la posicion es la celda y el
    // id sale del indice: un cofre colocado no se saca, asi que no cambia.
    out.objects.reserve(out.objects.size() + placed_chests.size());
    for (std::size_t i = 0; i < placed_chests.size(); ++i) {
        const Chest& chest = placed_chests[i];
        const TilePos tile = chest.get_tile();
        out.objects.push_back(WorldObjectSnapshot{
                .object_id = chest.get_object_id(),
                .zone_id = chest.get_zone_id(),
                .type = ObjectType::CHEST,
                .item_type = ItemType::CHEST,
                .pos_x = static_cast<float>(tile.x),
                .pos_y = static_cast<float>(tile.y),
        });
    }

    out.objects.reserve(out.objects.size() + placed_furniture.size());
    for (std::size_t i = 0; i < placed_furniture.size(); ++i) {
        const Furniture& piece = placed_furniture[i];
        const TilePos tile = piece.get_tile();
        out.objects.push_back(WorldObjectSnapshot{
                .object_id = piece.get_object_id(),
                .zone_id = piece.get_zone_id(),
                .type = ObjectType::FURNITURE,
                .item_type = piece.get_type(),
                .pos_x = static_cast<float>(tile.x),
                .pos_y = static_cast<float>(tile.y),
        });
    }

    out.objects.reserve(out.objects.size() + placed_beds.size());
    for (const Bed& bed: placed_beds) {
        const TilePos origin = bed.get_origin();
        out.objects.push_back(WorldObjectSnapshot{
                .object_id = bed.get_object_id(),
                .zone_id = bed.get_zone_id(),
                .type = ObjectType::BED,
                .item_type = ItemType::BED,
                .pos_x = static_cast<float>(origin.x),
                .pos_y = static_cast<float>(origin.y),
        });
    }

    out.modified_tiles.reserve(tilled_soil.size());
    for (const auto& [tile, plot]: tilled_soil) {
        out.modified_tiles.push_back(TileCropSnapshot{
                .tile_x = tile.x,
                .tile_y = tile.y,
                .crop_type = plot.crop_type(),
                .growth_percent = plot.growth_percent(),
                .is_tilled = true,
                .is_watered = plot.is_watered(),
                .needs_water = plot.has_crop() && plot.needs_water(elapsed_minutes),
        });
    }
}

const std::map<TilePos, SoilTile>& Farm::soil() const { return tilled_soil; }

bool Farm::place_chest(TilePos tile, uint16_t zone_id, uint32_t object_id) {
    if (chest_at(zone_id, tile) != nullptr || furniture_at(zone_id, tile) != nullptr ||
        bed_at(zone_id, tile) != nullptr) {
        return false;
    }
    const uint32_t id = object_id == 0 ? next_object_id++ : object_id;
    next_object_id = std::max(next_object_id, id + 1);
    placed_chests.emplace_back(tile, zone_id, id);
    return true;
}

Chest* Farm::chest_at(uint16_t zone_id, TilePos tile) {
    for (Chest& chest: placed_chests) {
        // cppcheck-suppress useStlAlgorithm
        if (chest.get_zone_id() == zone_id && chest.get_tile() == tile) {
            return &chest;
        }
    }
    return nullptr;
}

const Chest* Farm::chest_at(uint16_t zone_id, TilePos tile) const {
    for (const Chest& chest: placed_chests) {
        // cppcheck-suppress useStlAlgorithm
        if (chest.get_zone_id() == zone_id && chest.get_tile() == tile) {
            return &chest;
        }
    }
    return nullptr;
}

const std::vector<Chest>& Farm::chests() const { return placed_chests; }

void Farm::configure_house_zone(const Zone& house_zone) {
    house_zone_id = house_zone.id();
    house_chest_tiles.clear();
    house_bed_origins.clear();
    for (uint16_t y = 0; y < house_zone.height(); ++y) {
        for (uint16_t x = 0; x < house_zone.width(); ++x) {
            const TilePos tile(x, y);
            if (can_hold_chest(house_zone, tile)) {
                house_chest_tiles.insert(tile);
            }
            if (can_hold_bed(house_zone, tile)) {
                house_bed_origins.insert(tile);
            }
        }
    }
}

std::vector<ChestSave> Farm::chests_to_save() const {
    std::vector<ChestSave> result;
    result.reserve(placed_chests.size());
    for (const Chest& chest: placed_chests) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(ChestSave{chest.get_zone_id(), chest.get_tile().x, chest.get_tile().y,
                                   chest.get_items().all(), chest.get_object_id()});
    }
    return result;
}

void Farm::restore_chests(const std::vector<ChestSave>& saved_chests) {
    placed_chests.clear();

    // A diferencia de los animales, sin casa se descartan: un cofre solo
    // tiene sentido adentro de la casa.
    if (!house_zone_id.has_value()) {
        return;
    }

    for (const ChestSave& saved: saved_chests) {
        const TilePos tile(saved.tile_x, saved.tile_y);
        if (saved.zone_id != *house_zone_id || !house_chest_tiles.contains(tile) ||
            !place_chest(tile, *house_zone_id, saved.object_id)) {
            continue;
        }

        ItemContainer& items = placed_chests.back().get_items();
        const std::size_t count = std::min(saved.slots.size(), items.size());
        for (std::size_t i = 0; i < count; ++i) {
            items.set_slot(i, saved.slots[i]);
        }
    }
}

bool Farm::place_furniture(TilePos tile, uint16_t zone_id, ItemType type, uint32_t object_id) {
    if (furniture_at(zone_id, tile) != nullptr || chest_at(zone_id, tile) != nullptr ||
        bed_at(zone_id, tile) != nullptr) {
        return false;
    }
    const uint32_t id = object_id == 0 ? next_object_id++ : object_id;
    next_object_id = std::max(next_object_id, id + 1);
    placed_furniture.emplace_back(tile, zone_id, type, id);
    return true;
}

Furniture* Farm::furniture_at(uint16_t zone_id, TilePos tile) {
    for (Furniture& piece: placed_furniture) {
        // cppcheck-suppress useStlAlgorithm
        if (piece.get_zone_id() == zone_id && piece.get_tile() == tile) {
            return &piece;
        }
    }
    return nullptr;
}

const Furniture* Farm::furniture_at(uint16_t zone_id, TilePos tile) const {
    for (const Furniture& piece: placed_furniture) {
        // cppcheck-suppress useStlAlgorithm
        if (piece.get_zone_id() == zone_id && piece.get_tile() == tile) {
            return &piece;
        }
    }
    return nullptr;
}

const std::vector<Furniture>& Farm::furniture() const { return placed_furniture; }

void Farm::clear_furniture_zones() { furniture_tiles.clear(); }

void Farm::configure_furniture_zone(const Zone& zone) {
    if (zone.type() != ZoneType::HOUSE && zone.type() != ZoneType::FARM) {
        return;
    }
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            const TilePos tile(x, y);
            if (can_hold_furniture(zone, tile)) {
                furniture_tiles.emplace(zone.id(), tile);
            }
        }
    }
}

std::vector<FurnitureSave> Farm::furniture_to_save() const {
    std::vector<FurnitureSave> result;
    result.reserve(placed_furniture.size());
    for (const Furniture& piece: placed_furniture) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(FurnitureSave{piece.get_zone_id(), piece.get_tile().x, piece.get_tile().y,
                                       piece.get_type(), piece.get_object_id()});
    }
    return result;
}

void Farm::restore_furniture(const std::vector<FurnitureSave>& saved_furniture) {
    placed_furniture.clear();
    for (const FurnitureSave& saved: saved_furniture) {
        const TilePos tile(saved.tile_x, saved.tile_y);
        if (furniture_tiles.contains({saved.zone_id, tile})) {
            place_furniture(tile, saved.zone_id, saved.type, saved.object_id);
        }
    }
}

bool Farm::place_bed(const std::string& owner, TilePos origin, uint16_t zone_id,
                     uint32_t object_id) {
    for (uint16_t y = origin.y; y < origin.y + BED_HEIGHT; ++y) {
        for (uint16_t x = origin.x; x < origin.x + BED_WIDTH; ++x) {
            const TilePos tile(x, y);
            if (chest_at(zone_id, tile) != nullptr || furniture_at(zone_id, tile) != nullptr) {
                return false;
            }
        }
    }
    const bool overlaps_other_bed =
            std::any_of(placed_beds.begin(), placed_beds.end(), [&](const Bed& other) {
                return other.overlaps(zone_id, origin, BED_WIDTH, BED_HEIGHT);
            });
    if (overlaps_other_bed) {
        return false;
    }

    const uint32_t id = object_id == 0 ? next_object_id++ : object_id;
    next_object_id = std::max(next_object_id, id + 1);
    placed_beds.emplace_back(owner, origin, zone_id, id);
    return true;
}

const Bed* Farm::bed_at(uint16_t zone_id, TilePos tile) const {
    for (const Bed& bed: placed_beds) {
        // cppcheck-suppress useStlAlgorithm
        if (bed.covers(zone_id, tile)) {
            return &bed;
        }
    }
    return nullptr;
}

const Bed* Farm::bed_of(const std::string& owner) const {
    for (const Bed& bed: placed_beds) {
        // cppcheck-suppress useStlAlgorithm
        if (bed.belongs_to(owner)) {
            return &bed;
        }
    }
    return nullptr;
}

std::vector<BedSave> Farm::beds_to_save() const {
    std::vector<BedSave> result;
    result.reserve(placed_beds.size());
    for (const Bed& bed: placed_beds) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(BedSave{bed.get_owner(), bed.get_zone_id(), bed.get_origin().x,
                                 bed.get_origin().y, bed.get_object_id()});
    }
    return result;
}

void Farm::restore_beds(const std::vector<BedSave>& saved_beds) {
    placed_beds.clear();

    if (!house_zone_id.has_value()) {
        return;
    }

    for (const BedSave& saved: saved_beds) {
        const TilePos origin(saved.tile_x, saved.tile_y);
        if (saved.zone_id == *house_zone_id && house_bed_origins.contains(origin)) {
            place_bed(saved.owner, origin, saved.zone_id, saved.object_id);
        }
    }
}
