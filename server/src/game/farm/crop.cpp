#include "crop.h"

#include <algorithm>

namespace {

constexpr std::array<CropData, CROP_COUNT> CROPS = {{
        {CropType::STRAWBERRY, "frutilla", ItemType::STRAWBERRY_SEED, ItemType::STRAWBERRY, 2, 4, 2,
         false, 25},
        {CropType::GREEN_ONION, "cebolla de verdeo", ItemType::GREEN_ONION_SEED,
         ItemType::GREEN_ONION, 3, 2, 0, false, 12},
        {CropType::POTATO, "papa", ItemType::POTATO_SEED, ItemType::POTATO, 2, 3, 0, true, 18},
        {CropType::PUMPKIN, "calabaza", ItemType::PUMPKIN_SEED, ItemType::PUMPKIN, 1, 7, 0, false,
         50},
}};

}  // namespace

const std::array<CropData, CROP_COUNT>& all_crops() { return CROPS; }

const CropData* crop_data(CropType type) {
    auto it = std::find_if(CROPS.begin(), CROPS.end(),
                           [type](const CropData& crop) { return crop.type == type; });
    return it == CROPS.end() ? nullptr : &(*it);
}

CropType crop_from_seed(ItemType item) {
    auto it = std::find_if(CROPS.begin(), CROPS.end(),
                           [item](const CropData& crop) { return crop.seed == item; });
    return it == CROPS.end() ? CropType::NONE : it->type;
}

const CropData* crop_by_product(ItemType item) {
    auto it = std::find_if(CROPS.begin(), CROPS.end(),
                           [item](const CropData& crop) { return crop.product == item; });
    return it == CROPS.end() ? nullptr : &(*it);
}

const char* crop_name(CropType type) {
    const CropData* data = crop_data(type);
    return data == nullptr ? "nada" : data->name;
}
