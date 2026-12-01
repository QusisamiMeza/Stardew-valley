#ifndef CROP_CATALOG_H
#define CROP_CATALOG_H

#include "../../../../common/protocol/protocol_enums.h"
#include "../../config/game_data.h"

#include "crop.h"

// Los cultivos de la partida, con los datos que vienen de GameData
class CropCatalog {
public:
    explicit CropCatalog(const CropTable& crops);

    // Los datos de un cultivo, o nullptr si no esta (CropType::NONE incluido).
    const CropData* find(CropType type) const;

    // El cultivo que planta esa semilla, o CropType::NONE si el item no es una
    // semilla. Es lo que convierte la herramienta equipada en algo plantable.
    CropType from_seed(ItemType item) const;

    // Todos los cultivos, en el orden del enum.
    const CropTable& all() const;

    CropCatalog(const CropCatalog&) = delete;
    CropCatalog& operator=(const CropCatalog&) = delete;

private:
    CropTable crops;
};

#endif  // CROP_CATALOG_H
