#ifndef ANIMAL_H
#define ANIMAL_H

#include <cstddef>
#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"
#include "../../config/game_data.h"
#include "../utils/body.h"
#include "../utils/tile_pos.h"

class Animal {
public:
    // `data` es la fila del AnimalCatalog de la Farm: tiene que vivir mas que el animal.
    explicit Animal(const AnimalData& data, TilePos pos = TilePos(0, 0),
                    uint8_t days_since_product = 0, uint16_t zone_id = 0);

    Animal(const Animal&) = default;
    Animal& operator=(const Animal&) = default;
    Animal(Animal&&) noexcept = default;
    Animal& operator=(Animal&&) noexcept = default;

    // Avanza un dia en la produccion. Retorna true si paso a estar "listo" en este avance.
    bool advance_day();

    // Devuelve true si el animal ya produjo su producto y esta listo para recolectar/ordeñar.
    bool is_ready() const;

    // Fuerza al animal a estar listo para recolectar producto (cheat).
    void make_ready();

    // Recolecta el producto del animal. Retorna ItemType::NONE si no esta listo,
    // o el ItemType correspondiente reseteando el contador de dias si lo esta.
    ItemType collect();

    AnimalType get_type() const;
    TilePos get_position() const;
    void set_position(TilePos new_pos);
    uint8_t get_days_since_product() const;
    uint16_t get_zone_id() const;
    void set_zone_id(uint16_t new_zone_id);
    const AnimalData& get_animal_data() const;
    const Body& get_body() const;

private:
    const AnimalData* animal_data;
    TilePos pos;
    uint8_t days_since_product;
    uint16_t zone_id;
    Body body;
};

#endif  // ANIMAL_H
