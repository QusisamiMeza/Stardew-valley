#ifndef GAME_SAVE_H
#define GAME_SAVE_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../../common/game_types.h"
#include "../../../common/protocol/messages/inventory.h"
#include "../../../common/protocol/protocol_enums.h"

struct PlayerSave {
    std::string username;
    std::string name;
    PlayerAppearance appearance;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    uint16_t zone_id = 0;
    Direction facing = Direction::DOWN;
    uint16_t health_current = 0;
    uint16_t health_max = 0;
    uint16_t energy_current = 0;
    uint16_t energy_max = 0;
    uint32_t gold = 0;
    uint8_t equipped_slot = 0;
    std::vector<InventorySlot> inventory;
};

struct FarmTileSave {
    uint16_t tile_x = 0;
    uint16_t tile_y = 0;
    uint8_t waterings_today = 0;
    CropType crop = CropType::NONE;
    uint8_t days_growing = 0;
    uint8_t late_waterings = 0;
    uint8_t days_ready = 0;
};

struct AnimalSave {
    AnimalType type = AnimalType::NONE;
    uint8_t days_since_product = 0;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    uint16_t zone_id = 0;
};

struct ChestSave {
    uint16_t zone_id = 0;
    uint16_t tile_x = 0;
    uint16_t tile_y = 0;
    std::vector<InventorySlot> slots;
    uint32_t object_id = 0;
};

struct FurnitureSave {
    uint16_t zone_id = 0;
    uint16_t tile_x = 0;
    uint16_t tile_y = 0;
    ItemType type = ItemType::NONE;
    uint32_t object_id = 0;
};

struct BedSave {
    std::string owner;
    uint16_t zone_id = 0;
    uint16_t tile_x = 0;
    uint16_t tile_y = 0;
    uint32_t object_id = 0;
};

struct BundleRequirementSave {
    ItemType item_type = ItemType::NONE;
    uint32_t donated = 0;
};

struct BundleSave {
    BundleType type = BundleType::CROPS;
    bool completed = false;
    bool reward_applied = false;
    uint32_t donated_gold = 0;
    std::vector<BundleRequirementSave> requirements;

    // Progreso del set de pelea. Son banderas globales del bundle.
    bool skeletons_completed = false;
    bool vampires_completed = false;
    bool orcs_completed = false;
    bool skull_completed = false;
};

struct GameSave {
    uint32_t version = 1;
    std::string game_name;
    std::string invite_code;
    std::string map_id;
    std::string owner_username;
    std::string owner_name;
    PlayerAppearance owner_appearance;
    bool multiplayer = false;
    uint8_t current_day = 1;
    uint8_t robin_page = 0;
    bool market_bonus_active = false;
    bool market_bonus_pending = false;
    std::vector<PlayerSave> players;
    std::vector<FarmTileSave> farm_tiles;
    std::vector<AnimalSave> animals;
    std::vector<ChestSave> chests;
    std::vector<FurnitureSave> furniture;
    std::vector<BedSave> beds;
    std::vector<BundleSave> bundles;

    bool has_user(const std::string& username) const;
    std::string player_name_for(const std::string& username) const;
    PlayerAppearance player_appearance_for(const std::string& username) const;
};

#endif  // GAME_SAVE_H
