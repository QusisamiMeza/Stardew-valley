#ifndef ENTITY_SPAWN_H
#define ENTITY_SPAWN_H

#include <cstdint>
#include <string>
#include <vector>

enum class EntityKind : uint8_t {
    BED = 0,
    SPAWN_POINT,
    PORTAL,
    NPC,
    CHEST,
    BUNDLE,
};


const std::string PORTAL_NEXT_LABEL = "next";  // al nivel siguiente (el 10 vuelve a la entrada)
const std::string PORTAL_EXIT_LABEL = "exit";  // a la entrada
const std::string CHEST_LABEL = "chest";
const std::string PLAYER_SPAWN_LABEL = "player";
const std::string BUNDLE_CROPS_LABEL = "crops";
const std::string BUNDLE_METALS_LABEL = "metals";
const std::string BUNDLE_ANIMAL_PRODUCTS_LABEL = "animal_products";
const std::string BUNDLE_COMBAT_LABEL = "combat";
const std::string BUNDLE_MONEY_LABEL = "money";
const std::vector<std::string> BUNDLE_LABELS = {BUNDLE_CROPS_LABEL, BUNDLE_METALS_LABEL,
                                                BUNDLE_ANIMAL_PRODUCTS_LABEL, BUNDLE_COMBAT_LABEL,
                                                BUNDLE_MONEY_LABEL};

struct EntitySpawn {
    EntityKind kind = EntityKind::BED;
    float x = 0.0f;
    float y = 0.0f;
    uint16_t target_zone = 0;
    float target_x = 0.0f;
    float target_y = 0.0f;
    std::string label;
    std::string asset_path;
};

const char* entity_kind_name(EntityKind kind);
bool entity_kind_from_name(const std::string& name, EntityKind& kind);

bool is_solid_entity(EntityKind kind);

#endif  // ENTITY_SPAWN_H
