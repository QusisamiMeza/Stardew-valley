#include "crop.h"

#include <algorithm>

#include "quality.h"

namespace {

constexpr std::array<CropData, CROP_COUNT> CROPS = {{
        {CropType::STRAWBERRY, "frutilla", ItemType::STRAWBERRY_SEED, ItemType::STRAWBERRY, 2, 4, 2,
         false, 25},
        {CropType::GREEN_ONION, "cebolla de verdeo", ItemType::GREEN_ONION_SEED,
         ItemType::GREEN_ONION, 3, 2, 0, false, 12},
        {CropType::POTATO, "papa", ItemType::POTATO_SEED, ItemType::POTATO, 2, 3, 0, true, 18},
        {CropType::PUMPKIN, "calabaza", ItemType::PUMPKIN_SEED, ItemType::PUMPKIN, 1, 7, 0, false,
         50},
}};

}  // namespace

const std::array<CropData, CROP_COUNT>& all_crops() { return CROPS; }

const CropData* crop_data(CropType type) {
    auto it = std::find_if(CROPS.begin(), CROPS.end(),
                           [type](const CropData& crop) { return crop.type == type; });
    return it == CROPS.end() ? nullptr : &(*it);
}

CropType crop_from_seed(ItemType item) {
    auto it = std::find_if(CROPS.begin(), CROPS.end(),
                           [item](const CropData& crop) { return crop.seed == item; });
    return it == CROPS.end() ? CropType::NONE : it->type;
}

const char* crop_name(CropType type) {
    const CropData* data = crop_data(type);
    return data == nullptr ? "nada" : data->name;
}

Crop::Crop(const CropData& data): Crop(data, CropProgress{}) {}

Crop::Crop(const CropData& data, const CropProgress& progress): data(&data), progress(progress) {}

CropType Crop::get_type() const { return data->type; }

const CropData& Crop::get_data() const { return *data; }

uint8_t Crop::get_days_growing() const { return progress.days_growing; }

uint8_t Crop::get_late_waterings() const { return progress.late_waterings; }

uint8_t Crop::get_days_ready() const { return progress.days_ready; }

bool Crop::is_ready() const { return data->is_ready(progress.days_growing); }

uint8_t Crop::growth_percent() const { return data->growth_percent(progress.days_growing); }

bool Crop::needs_water(uint16_t elapsed_minutes, uint8_t waterings_today) const {
    if (is_ready()) {
        return false;
    }
    return data->needs_water_at(elapsed_minutes, waterings_today);
}

void Crop::on_watered(uint16_t elapsed_minutes, uint8_t watering_index) {
    if (data->is_watering_late(elapsed_minutes, watering_index)) {
        progress.late_waterings = add_saturating(progress.late_waterings, 1);
    }
}

bool Crop::advance_day(uint8_t waterings_today) {
    const bool was_ready = is_ready();
    const bool grew = !was_ready && data->was_watered_enough(waterings_today);

    if (grew) {
        progress.days_growing = add_saturating(progress.days_growing, 1);
        progress.late_waterings =
                add_saturating(progress.late_waterings, missing_waterings(waterings_today));
    }

    if (was_ready) {
        progress.days_ready = add_saturating(progress.days_ready, 1);
    }

    return grew;
}

bool Crop::harvest() {
    progress.late_waterings = 0;
    progress.days_ready = 0;

    if (data->regrow_days == 0) {
        return false;
    }

    progress.days_growing = static_cast<uint8_t>(data->days_to_harvest - data->regrow_days);
    return true;
}

Quality Crop::product_quality(uint8_t luck_roll) const {
    return quality::from_debt(quality::debt_of(progress.late_waterings, progress.days_ready),
                              luck_roll);
}

uint8_t Crop::missing_waterings(uint8_t waterings_today) const {
    if (waterings_today >= data->waterings_per_day) {
        return 0;
    }
    return static_cast<uint8_t>(data->waterings_per_day - waterings_today);
}

uint8_t Crop::add_saturating(uint8_t current, uint8_t amount) {
    const unsigned total = static_cast<unsigned>(current) + amount;
    return total > UINT8_MAX ? UINT8_MAX : static_cast<uint8_t>(total);
}
