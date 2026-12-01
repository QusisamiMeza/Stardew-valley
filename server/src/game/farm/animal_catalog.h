#ifndef ANIMAL_CATALOG_H
#define ANIMAL_CATALOG_H

#include "../../../../common/protocol/protocol_enums.h"
#include "../../config/game_data.h"

#include "animal.h"

// Los animales de la partida, con los datos que vienen de GameData
class AnimalCatalog {
public:
    explicit AnimalCatalog(const AnimalTable& animals);

    // Los datos de un animal, o nullptr si no esta (AnimalType::NONE incluido).
    const AnimalData* find(AnimalType type) const;

    // Todos los animales, en el orden del enum.
    const AnimalTable& all() const;

    AnimalCatalog(const AnimalCatalog&) = delete;
    AnimalCatalog& operator=(const AnimalCatalog&) = delete;

private:
    AnimalTable animals;
};

#endif  // ANIMAL_CATALOG_H
