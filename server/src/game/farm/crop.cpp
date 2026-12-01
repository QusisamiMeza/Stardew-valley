#include "crop.h"

#include "../game_clock.h"

#include "quality.h"

Crop::Crop(const CropData& data, uint16_t planted_at):
        data(&data), progress(), planted_at(planted_at) {}

Crop::Crop(const CropData& data, const CropProgress& progress):
        data(&data), progress(progress), planted_at(0) {}

CropType Crop::get_type() const { return data->type; }

const CropData& Crop::get_data() const { return *data; }

uint8_t Crop::get_days_growing() const { return progress.days_growing; }

uint8_t Crop::get_late_waterings() const { return progress.late_waterings; }

uint8_t Crop::get_days_ready() const { return progress.days_ready; }

bool Crop::is_ready() const { return progress.days_growing >= data->days_to_harvest; }

uint8_t Crop::growth_percent() const {
    if (data->days_to_harvest == 0 || is_ready()) {
        return 100;
    }
    return static_cast<uint8_t>(progress.days_growing * 100 / data->days_to_harvest);
}

bool Crop::needs_water(uint16_t elapsed_minutes, uint8_t waterings_today) const {
    if (is_ready()) {
        return false;
    }
    if (waterings_today >= data->waterings_per_day) {
        return false;
    }
    return waterings_today <= watering_window(elapsed_minutes);
}

void Crop::on_watered(uint16_t elapsed_minutes, uint8_t watering_index) {
    if (is_watering_late(elapsed_minutes, watering_index)) {
        progress.late_waterings = add_saturating(progress.late_waterings, 1);
    }
}

bool Crop::advance_day(uint8_t waterings_today) {
    const bool was_ready = is_ready();
    const bool grew = !was_ready && was_watered_enough(waterings_today);

    if (grew) {
        progress.days_growing = add_saturating(progress.days_growing, 1);
    }

    if (was_ready) {
        progress.days_ready = add_saturating(progress.days_ready, 1);
    } else {
        // El riego que nunca llego se cobra crezca o no la planta: si solo
        // contara al crecer, no regar saldria mas barato que regar tarde.
        progress.late_waterings =
                add_saturating(progress.late_waterings, missing_waterings(waterings_today));
    }

    planted_at = 0;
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

bool Crop::was_watered_enough(uint8_t waterings_today) const {
    const uint8_t required = (data->tolerates_skipped_watering && data->waterings_per_day > 0) ?
                                     static_cast<uint8_t>(data->waterings_per_day - 1) :
                                     data->waterings_per_day;
    return waterings_today >= required;
}

uint8_t Crop::watering_window(uint16_t elapsed_minutes) const {
    if (data->waterings_per_day == 0) {
        return 0;
    }
    const uint32_t window =
            static_cast<uint32_t>(elapsed_minutes) * data->waterings_per_day / DAY_LENGTH_MINUTES;
    // Las 2:00 justas caen fuera: son el limite superior del dia.
    return window >= data->waterings_per_day ? static_cast<uint8_t>(data->waterings_per_day - 1) :
                                               static_cast<uint8_t>(window);
}

bool Crop::is_watering_late(uint16_t elapsed_minutes, uint8_t watering_index) const {
    if (data->waterings_per_day == 0) {
        return false;
    }
    const uint16_t window_length = DAY_LENGTH_MINUTES / data->waterings_per_day;
    const uint16_t opens = static_cast<uint16_t>(watering_index * window_length);
    const uint16_t asked_at = opens > planted_at ? opens : planted_at;
    return elapsed_minutes >= asked_at + window_length / 2;
}

uint8_t Crop::missing_waterings(uint8_t waterings_today) const {
    uint8_t missing = 0;
    for (uint8_t index = waterings_today; index < data->waterings_per_day; ++index) {
        if (is_watering_late(DAY_LENGTH_MINUTES, index)) {
            ++missing;
        }
    }
    return missing;
}

uint8_t Crop::add_saturating(uint8_t current, uint8_t amount) {
    const unsigned total = static_cast<unsigned>(current) + amount;
    return total > UINT8_MAX ? UINT8_MAX : static_cast<uint8_t>(total);
}
