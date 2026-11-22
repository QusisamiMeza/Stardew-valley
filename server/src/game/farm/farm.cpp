#include "farm.h"

#include <algorithm>
#include <iostream>
#include <vector>

#include "../housing/bed_manager.h"
#include "map/map.h"
#include "map/zone.h"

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
        if (animal_data(saved.type) == nullptr) {
            continue;
        }

        const TilePos pos(tile_coord(saved.pos_x), tile_coord(saved.pos_y));

        if (barn_zone_id != 0) {
            if (saved.zone_id != barn_zone_id || !is_barn_walkable_tile(pos) ||
                animal_at(barn_zone_id, pos) != nullptr) {
                continue;
            }
            animals.emplace_back(saved.type, pos, saved.days_since_product, barn_zone_id);
        } else {
            if (animal_at(pos) != nullptr) {
                continue;
            }
            animals.emplace_back(saved.type, pos, saved.days_since_product, saved.zone_id);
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
    if (animal_data(type) == nullptr) {
        return std::nullopt;
    }

    if (barn_zone_id == 0) {
        constexpr std::size_t MAX_FALLBACK_ATTEMPTS = 256;
        const std::size_t start = animal_count(type);
        for (std::size_t attempt = 0; attempt < MAX_FALLBACK_ATTEMPTS; ++attempt) {
            const TilePos candidate = default_spawn_position(type, start + attempt);
            if (animal_at(candidate) == nullptr &&
                !has_solid_decoration_at(barn_zone_id, candidate)) {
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
            if (animal_at(candidate) == nullptr &&
                !has_solid_decoration_at(barn_zone_id, candidate)) {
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

    if (animal_at(pos) != nullptr || has_solid_decoration_at(barn_zone_id, pos)) {
        return false;
    }

    animals.emplace_back(type, pos, 0, barn_zone_id);
    return true;
}

std::size_t Farm::free_spawn_slots(AnimalType type) const {
    if (animal_data(type) == nullptr) {
        return 0;
    }
    if (barn_zone_id == 0) {
        return animal_capacity(type);
    }

    std::size_t free_count = 0;
    for (const TilePos& candidate: barn_spawn_candidates) {
        if (animal_at(candidate) == nullptr && !has_solid_decoration_at(barn_zone_id, candidate)) {
            // cppcheck-suppress useStlAlgorithm
            ++free_count;
        }
    }
    return free_count;
}

bool Farm::can_add_animals(AnimalType type, std::size_t count) const {
    return count <= animal_capacity(type) && count <= free_spawn_slots(type);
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

void Farm::collect_bodies(std::vector<const Body*>& out) const {
    for (const Animal& animal: animals) {
        // cppcheck-suppress useStlAlgorithm
        out.push_back(&animal.get_body());
    }

    for (const Chest& chest: placed_chests) {
        // cppcheck-suppress useStlAlgorithm
        out.push_back(&chest.get_body());
    }

    for (const PlacedDecoration& deco: placed_decorations) {
        deco.collect_bodies(out);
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
    // cppcheck-suppress useStlAlgorithm
    for (const Animal& animal: animals) {
        if (animal.get_zone_id() == zone_id && animal.get_position() == tile) {
            return true;
        }
    }
    return false;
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
    out.objects.reserve(out.objects.size() + placed_chests.size() + placed_decorations.size());
    for (const Chest& chest: placed_chests) {
        const TilePos tile = chest.get_tile();
        out.objects.push_back(WorldObjectSnapshot{
                .object_id = chest.get_id(),
                .zone_id = chest.get_zone_id(),
                .type = ObjectType::CHEST,
                .item_type = ItemType::CHEST,
                .pos_x = static_cast<float>(tile.x),
                .pos_y = static_cast<float>(tile.y),
        });
    }

    // Primero alfombras (capa inferior) y luego muebles/paredes para que el cliente
    // pueda dibujarlos en orden.
    for (const PlacedDecoration& deco: placed_decorations) {
        if (deco.get_surface() != PlacementSurface::FLOOR_UNDERLAY) {
            continue;
        }
        const TilePos anchor = deco.get_anchor();
        out.objects.push_back(WorldObjectSnapshot{
                .object_id = deco.get_id(),
                .zone_id = deco.get_zone_id(),
                .type = ObjectType::FURNITURE,
                .item_type = deco.get_item(),
                .pos_x = static_cast<float>(anchor.x),
                .pos_y = static_cast<float>(anchor.y),
        });
    }

    for (const PlacedDecoration& deco: placed_decorations) {
        if (deco.get_surface() == PlacementSurface::FLOOR_UNDERLAY) {
            continue;
        }
        const TilePos anchor = deco.get_anchor();
        out.objects.push_back(WorldObjectSnapshot{
                .object_id = deco.get_id(),
                .zone_id = deco.get_zone_id(),
                .type = ObjectType::FURNITURE,
                .item_type = deco.get_item(),
                .pos_x = static_cast<float>(anchor.x),
                .pos_y = static_cast<float>(anchor.y),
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

bool Farm::place_chest(TilePos tile, uint16_t zone_id) {
    if (chest_at(zone_id, tile) != nullptr) {
        return false;
    }
    placed_chests.emplace_back(tile, zone_id, next_object_id++);
    return true;
}

Chest* Farm::chest_at(uint16_t zone_id, TilePos tile) {
    const auto it = std::find_if(
            placed_chests.begin(), placed_chests.end(), [zone_id, tile](const Chest& chest) {
                return chest.get_zone_id() == zone_id && chest.get_tile() == tile;
            });
    return it == placed_chests.end() ? nullptr : &*it;
}

const Chest* Farm::chest_at(uint16_t zone_id, TilePos tile) const {
    const auto it = std::find_if(
            placed_chests.begin(), placed_chests.end(), [zone_id, tile](const Chest& chest) {
                return chest.get_zone_id() == zone_id && chest.get_tile() == tile;
            });
    return it == placed_chests.end() ? nullptr : &*it;
}

const std::vector<Chest>& Farm::chests() const { return placed_chests; }

void Farm::configure_house_zone(const Zone& house_zone) { house_zone_id = house_zone.id(); }

std::vector<ChestSave> Farm::chests_to_save() const {
    std::vector<ChestSave> result;
    result.reserve(placed_chests.size());
    for (const Chest& chest: placed_chests) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(ChestSave{chest.get_zone_id(), chest.get_tile().x, chest.get_tile().y,
                                   chest.get_items().all()});
    }
    return result;
}

void Farm::clear_chests() { placed_chests.clear(); }

void Farm::configure_protected_tiles(const Map& world_map, const BedManager& bed_manager) {
    protected_tiles.clear();

    for (const Zone& source: world_map.zones()) {
        for (const EntitySpawn& entity: source.entities()) {
            if (entity.kind != EntityKind::PORTAL) {
                continue;
            }
            const Zone* target = world_map.find_zone(entity.target_zone);
            if (target == nullptr) {
                continue;
            }
            const uint16_t tx = tile_coord(entity.target_x);
            const uint16_t ty = tile_coord(entity.target_y);
            if (target->in_bounds(tx, ty)) {
                protected_tiles[target->id()].insert(TilePos(tx, ty));
            }
        }
    }

    if (!house_zone_id.has_value()) {
        return;
    }

    const Zone* house_zone = world_map.find_zone(*house_zone_id);
    if (house_zone == nullptr) {
        return;
    }

    for (uint16_t slot = 0; slot < bed_manager.total_beds(); ++slot) {
        const Position wake = bed_manager.get_wake_position(slot);
        if (wake.x >= 0.0f && wake.y >= 0.0f) {
            const uint16_t wx = tile_coord(wake.x);
            const uint16_t wy = tile_coord(wake.y);
            if (house_zone->in_bounds(wx, wy)) {
                protected_tiles[*house_zone_id].insert(TilePos(wx, wy));
            }
        }
        const TilePos bed_tile = bed_manager.get_bed_tile(slot);
        if (house_zone->in_bounds(bed_tile.x, bed_tile.y)) {
            protected_tiles[*house_zone_id].insert(bed_tile);
        }
    }
}

bool Farm::is_protected_cell(const Zone& zone, TilePos cell) const {
    const auto protected_it = protected_tiles.find(zone.id());
    if (protected_it != protected_tiles.end() && protected_it->second.contains(cell)) {
        return true;
    }

    if (zone.find_entity_at(EntityKind::SPAWN_POINT, cell.x, cell.y) != nullptr) {
        return true;
    }

    // Posicion fija donde despierta un jugador sin cama en wake_in_house (5.5, 3.5).
    if (zone.type() == ZoneType::HOUSE && cell == TilePos(5, 3)) {
        return true;
    }

    // La celda misma y sus cuatro vecinas.
    const int offset_x[5] = {0, 0, 0, -1, 1};
    const int offset_y[5] = {0, -1, 1, 0, 0};
    for (int index = 0; index < 5; ++index) {
        const int nx = static_cast<int>(cell.x) + offset_x[index];
        const int ny = static_cast<int>(cell.y) + offset_y[index];
        if (nx < 0 || ny < 0 || nx >= static_cast<int>(zone.width()) ||
            ny >= static_cast<int>(zone.height())) {
            continue;
        }
        const uint16_t ux = static_cast<uint16_t>(nx);
        const uint16_t uy = static_cast<uint16_t>(ny);
        if (zone.find_entity_at(EntityKind::PORTAL, ux, uy) != nullptr ||
            zone.find_entity_at(EntityKind::BED, ux, uy) != nullptr) {
            return true;
        }
    }

    return false;
}

bool Farm::place_decoration(TilePos anchor, uint16_t zone_id, const DecorationData& data) {
    // cppcheck-suppress useStlAlgorithm
    for (const PlacedDecoration& existing: placed_decorations) {
        if (existing.get_surface() == data.surface &&
            existing.overlaps(zone_id, anchor, data.footprint_w, data.footprint_h)) {
            return false;
        }
    }
    placed_decorations.emplace_back(next_object_id++, anchor, zone_id, data);
    return true;
}

void Farm::clear_decorations() { placed_decorations.clear(); }

std::optional<ItemType> Farm::remove_decoration_at(uint16_t zone_id, TilePos cell) {
    // Prioriza muebles/paredes por sobre alfombras si comparten celda.
    auto match = placed_decorations.end();
    for (auto it = placed_decorations.begin(); it != placed_decorations.end(); ++it) {
        if (!it->covers(zone_id, cell)) {
            continue;
        }
        if (it->get_surface() != PlacementSurface::FLOOR_UNDERLAY) {
            match = it;
            break;
        }
        if (match == placed_decorations.end()) {
            match = it;
        }
    }
    if (match == placed_decorations.end()) {
        return std::nullopt;
    }
    const ItemType removed = match->get_item();
    placed_decorations.erase(match);
    return removed;
}

bool Farm::has_decoration_at(uint16_t zone_id, TilePos cell) const {
    return decoration_at(zone_id, cell) != nullptr;
}

bool Farm::has_decoration_at(uint16_t zone_id, TilePos cell, PlacementSurface surface) const {
    // cppcheck-suppress useStlAlgorithm
    for (const PlacedDecoration& deco: placed_decorations) {
        if (deco.get_surface() == surface && deco.covers(zone_id, cell)) {
            return true;
        }
    }
    return false;
}

bool Farm::has_solid_decoration_at(uint16_t zone_id, TilePos cell) const {
    const PlacedDecoration* deco = decoration_at(zone_id, cell);
    return deco != nullptr && deco->is_solid();
}

const PlacedDecoration* Farm::decoration_at(uint16_t zone_id, TilePos cell) const {
    const PlacedDecoration* underlay = nullptr;
    for (const PlacedDecoration& deco: placed_decorations) {
        if (!deco.covers(zone_id, cell)) {
            continue;
        }
        if (deco.get_surface() != PlacementSurface::FLOOR_UNDERLAY) {
            return &deco;
        }
        if (underlay == nullptr) {
            underlay = &deco;
        }
    }
    return underlay;
}

const std::vector<PlacedDecoration>& Farm::decorations() const { return placed_decorations; }

std::vector<DecorationSave> Farm::decorations_to_save() const {
    std::vector<DecorationSave> result;
    result.reserve(placed_decorations.size());
    for (const PlacedDecoration& deco: placed_decorations) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(DecorationSave{deco.get_zone_id(), deco.get_anchor().x,
                                        deco.get_anchor().y, deco.get_item()});
    }
    return result;
}
