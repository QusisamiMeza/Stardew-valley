#include "crop_catalog.h"

CropCatalog::CropCatalog(const CropTable& crops): crops(crops) {}

const CropData* CropCatalog::find(CropType type) const {
    const auto it = crops.find(type);
    return it == crops.end() ? nullptr : &it->second;
}

CropType CropCatalog::from_seed(ItemType item) const {
    for (const auto& [type, crop]: crops) {
        // cppcheck-suppress useStlAlgorithm
        if (crop.seed == item) {
            return type;
        }
    }
    return CropType::NONE;
}

const CropTable& CropCatalog::all() const { return crops; }
