#include "animal.h"

#include <stdexcept>

namespace {

const std::array<AnimalData, ANIMAL_COUNT> ANIMALS = {{
        {AnimalType::COW, "vaca", ItemType::MILK, 2, true, 80, 20, 30, 5},
        {AnimalType::HEN, "gallina", ItemType::EGG, 1, false, 20, 5, 3, 10},
}};

}  // namespace

const std::array<AnimalData, ANIMAL_COUNT>& all_animals() { return ANIMALS; }

const AnimalData* animal_data(AnimalType type) {
    for (const auto& data: ANIMALS) {
        // cppcheck-suppress useStlAlgorithm
        if (data.type == type) {
            return &data;
        }
    }
    return nullptr;
}

const AnimalData* animal_by_product(ItemType item) {
    for (const auto& data: ANIMALS) {
        // cppcheck-suppress useStlAlgorithm
        if (data.product == item) {
            return &data;
        }
    }
    return nullptr;
}

const char* animal_name(AnimalType type) {
    const AnimalData* data = animal_data(type);
    return data != nullptr ? data->name : "desconocido";
}

Animal::Animal(AnimalType type, TilePos pos, uint8_t days_since_product, uint16_t zone_id):
        type(type),
        pos(pos),
        days_since_product(days_since_product),
        zone_id(zone_id),
        body(Position(static_cast<float>(pos.x) + 0.5f, static_cast<float>(pos.y) + 1.0f),
             Hitbox(0.4f, 0.6f), zone_id) {}

bool Animal::advance_day() {
    const AnimalData& data = get_animal_data();

    if (days_since_product >= data.production_interval_days) {
        return false;
    }

    ++days_since_product;
    return days_since_product >= data.production_interval_days;
}

bool Animal::is_ready() const {
    return days_since_product >= get_animal_data().production_interval_days;
}

void Animal::make_ready() { days_since_product = get_animal_data().production_interval_days; }

ItemType Animal::collect() {
    const AnimalData& data = get_animal_data();

    if (days_since_product < data.production_interval_days) {
        return ItemType::NONE;
    }

    days_since_product = 0;
    return data.product;
}

AnimalType Animal::get_type() const { return type; }

TilePos Animal::get_position() const { return pos; }

void Animal::set_position(TilePos new_pos) {
    pos = new_pos;
    body.pos = Position(static_cast<float>(new_pos.x) + 0.5f, static_cast<float>(new_pos.y) + 1.0f);
}

uint8_t Animal::get_days_since_product() const { return days_since_product; }

uint16_t Animal::get_zone_id() const { return zone_id; }

void Animal::set_zone_id(uint16_t new_zone_id) {
    zone_id = new_zone_id;
    body.player_zone_id = new_zone_id;
}

const Body& Animal::get_body() const { return body; }

const AnimalData& Animal::get_animal_data() const {
    const AnimalData* data = animal_data(type);
    if (data == nullptr) {
        throw std::runtime_error("Animal con tipo invalido");
    }
    return *data;
}
