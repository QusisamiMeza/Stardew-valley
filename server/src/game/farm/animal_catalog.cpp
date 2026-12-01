#include "animal_catalog.h"

AnimalCatalog::AnimalCatalog(const AnimalTable& animals): animals(animals) {}

const AnimalData* AnimalCatalog::find(AnimalType type) const {
    const auto it = animals.find(type);
    return it == animals.end() ? nullptr : &it->second;
}

const AnimalTable& AnimalCatalog::all() const { return animals; }
