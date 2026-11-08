#ifndef ANIMAL_H
#define ANIMAL_H

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"
#include "../utils/position.h"

struct AnimalData {
    AnimalType type;
    const char* name;
    ItemType product;
    uint8_t production_interval_days;
    bool requires_interaction;
    uint32_t purchase_price;
    uint32_t product_sell_price;
    uint8_t max_per_farm;
};

constexpr std::size_t ANIMAL_COUNT = 2;

const std::array<AnimalData, ANIMAL_COUNT>& all_animals();

const AnimalData* animal_data(AnimalType type);

const char* animal_name(AnimalType type);

class Animal {
public:
    explicit Animal(AnimalType type, Position pos = Position{0.0f, 0.0f},
                    uint8_t days_since_product = 0);

    Animal(const Animal&) = default;
    Animal& operator=(const Animal&) = default;
    Animal(Animal&&) noexcept = default;
    Animal& operator=(Animal&&) noexcept = default;

    // Avanza un dia en la produccion. Retorna true si paso a estar "listo" en este avance.
    bool advance_day();

    // Devuelve true si el animal ya produjo su producto y esta listo para recolectar/ordeñar.
    bool is_ready() const;

    // Recolecta el producto del animal. Retorna ItemType::NONE si no esta listo,
    // o el ItemType correspondiente reseteando el contador de dias si lo esta.
    ItemType collect();

    AnimalType get_type() const;
    Position get_position() const;
    void set_position(Position new_pos);
    uint8_t get_days_since_product() const;
    const AnimalData& get_animal_data() const;

private:
    AnimalType type;
    Position pos;
    uint8_t days_since_product;
};

#endif  // ANIMAL_H
