#include "animal.h"

Animal::Animal(const AnimalData& data, TilePos pos, uint8_t days_since_product, uint16_t zone_id):
        animal_data(&data),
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

AnimalType Animal::get_type() const { return animal_data->type; }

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

const AnimalData& Animal::get_animal_data() const { return *animal_data; }
