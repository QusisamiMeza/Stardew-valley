#include "animal.h"

#include <stdexcept>

namespace {

const std::array<AnimalData, ANIMAL_COUNT> ANIMALS = {{
        {AnimalType::COW, "vaca", ItemType::MILK, 2, true, 80, 30, 5},
        {AnimalType::HEN, "gallina", ItemType::EGG, 1, false, 20, 3, 10},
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

const char* animal_name(AnimalType type) {
    const AnimalData* data = animal_data(type);
    return data != nullptr ? data->name : "desconocido";
}

Animal::Animal(AnimalType type, Position pos, uint8_t days_since_product):
        type(type), pos(pos), days_since_product(days_since_product) {}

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

ItemType Animal::collect() {
    const AnimalData& data = get_animal_data();

    if (days_since_product < data.production_interval_days) {
        return ItemType::NONE;
    }

    days_since_product = 0;
    return data.product;
}

AnimalType Animal::get_type() const { return type; }

Position Animal::get_position() const { return pos; }

void Animal::set_position(Position new_pos) { pos = new_pos; }

uint8_t Animal::get_days_since_product() const { return days_since_product; }

const AnimalData& Animal::get_animal_data() const {
    const AnimalData* data = animal_data(type);
    if (data == nullptr) {
        throw std::runtime_error("Animal con tipo invalido");
    }
    return *data;
}
