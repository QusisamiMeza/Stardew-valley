#include "soil_tile.h"

#include <utility>

SoilTile::SoilTile(std::optional<Crop> crop, uint8_t waterings_today):
        planted_crop(std::move(crop)), waterings_today(waterings_today) {}

SoilTile SoilTile::from_save(const FarmTileSave& save) {
    const CropData* data = crop_data(save.crop);
    if (data == nullptr) {
        return SoilTile(std::nullopt, save.waterings_today);
    }

    CropProgress progress;
    progress.days_growing = save.days_growing;
    progress.late_waterings = save.late_waterings;
    progress.days_ready = save.days_ready;
    return SoilTile(Crop(*data, progress), save.waterings_today);
}

FarmTileSave SoilTile::to_save(TilePos pos) const {
    FarmTileSave tile;
    tile.tile_x = pos.x;
    tile.tile_y = pos.y;
    tile.waterings_today = waterings_today;
    if (planted_crop.has_value()) {
        tile.crop = planted_crop->get_type();
        tile.days_growing = planted_crop->get_days_growing();
        tile.late_waterings = planted_crop->get_late_waterings();
        tile.days_ready = planted_crop->get_days_ready();
    } else {
        tile.crop = CropType::NONE;
        tile.days_growing = 0;
        tile.late_waterings = 0;
        tile.days_ready = 0;
    }
    return tile;
}

bool SoilTile::is_watered() const { return waterings_today > 0; }

bool SoilTile::has_crop() const { return planted_crop.has_value(); }

CropType SoilTile::crop_type() const {
    return planted_crop.has_value() ? planted_crop->get_type() : CropType::NONE;
}

const std::optional<Crop>& SoilTile::get_crop() const { return planted_crop; }

uint8_t SoilTile::get_waterings_today() const { return waterings_today; }

bool SoilTile::needs_water(uint16_t elapsed_minutes) const {
    if (!planted_crop.has_value()) {
        return waterings_today == 0;
    }
    return planted_crop->needs_water(elapsed_minutes, waterings_today);
}

bool SoilTile::water(uint16_t elapsed_minutes) {
    if (!needs_water(elapsed_minutes)) {
        return false;
    }
    if (planted_crop.has_value()) {
        planted_crop->on_watered(elapsed_minutes, waterings_today);
    }
    waterings_today += 1;
    return true;
}

void SoilTile::water_fully() {
    if (!planted_crop.has_value()) {
        waterings_today = 1;
        return;
    }
    if (planted_crop->is_ready()) {
        return;
    }
    waterings_today = planted_crop->get_data().waterings_per_day;
}

void SoilTile::plant(CropType new_crop, uint16_t elapsed_minutes) {
    const CropData* data = crop_data(new_crop);
    if (data == nullptr) {
        return;
    }
    planted_crop.emplace(*data, elapsed_minutes);
}

void SoilTile::harvest() {
    if (!planted_crop.has_value()) {
        return;
    }
    if (!planted_crop->harvest()) {
        planted_crop.reset();
    }
}

bool SoilTile::advance_day() {
    bool grew = false;
    if (planted_crop.has_value()) {
        grew = planted_crop->advance_day(waterings_today);
    }
    waterings_today = 0;
    return grew;
}

bool SoilTile::is_ready() const { return planted_crop.has_value() && planted_crop->is_ready(); }

uint8_t SoilTile::growth_percent() const {
    return planted_crop.has_value() ? planted_crop->growth_percent() : 0;
}

Quality SoilTile::product_quality(uint8_t luck_roll) const {
    if (planted_crop.has_value()) {
        return planted_crop->product_quality(luck_roll);
    }
    return Quality::BASE;
}
