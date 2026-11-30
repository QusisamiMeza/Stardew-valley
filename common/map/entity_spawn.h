#ifndef ENTITY_SPAWN_H
#define ENTITY_SPAWN_H

#include <cstdint>
#include <string>
#include <vector>

enum class EntityKind : uint8_t {
    SPAWN_POINT = 0,
    PORTAL,
    NPC,
    CHEST,
    BUNDLE,
    TRAP,
};


const char PORTAL_NEXT_LABEL[] = "next";  // al nivel siguiente de la mazmorra
const char PORTAL_EXIT_LABEL[] = "exit";  // a la entrada de la mazmorra
const char CHEST_LABEL[] = "chest";
const char PLAYER_SPAWN_LABEL[] = "player";
const char ENEMY_SPAWN_LABEL[] = "enemy_spawn";  // punto donde el servidor respawnea enemigos

const char TRAP_SPIKES_LABEL[] = "spikes";
const char TRAP_FLAMETHROWER_UP_LABEL[] = "flamethrower_up";
const char TRAP_FLAMETHROWER_DOWN_LABEL[] = "flamethrower_down";
const char TRAP_FLAMETHROWER_LEFT_LABEL[] = "flamethrower_left";
const char TRAP_FLAMETHROWER_RIGHT_LABEL[] = "flamethrower_right";
const std::vector<std::string> TRAP_FLAMETHROWER_LABELS = {
        TRAP_FLAMETHROWER_UP_LABEL, TRAP_FLAMETHROWER_DOWN_LABEL, TRAP_FLAMETHROWER_LEFT_LABEL,
        TRAP_FLAMETHROWER_RIGHT_LABEL};

const char BUNDLE_CROPS_LABEL[] = "crops";
const char BUNDLE_METALS_LABEL[] = "metals";
const char BUNDLE_ANIMAL_PRODUCTS_LABEL[] = "animal_products";
const char BUNDLE_COMBAT_LABEL[] = "combat";
const char BUNDLE_MONEY_LABEL[] = "money";
const std::vector<std::string> BUNDLE_LABELS = {BUNDLE_CROPS_LABEL, BUNDLE_METALS_LABEL,
                                                BUNDLE_ANIMAL_PRODUCTS_LABEL, BUNDLE_COMBAT_LABEL,
                                                BUNDLE_MONEY_LABEL};

const char MERCHANT_PIERRE_LABEL[] = "pierre";
const char MERCHANT_MARNIE_LABEL[] = "marnie";
const char MERCHANT_CLINT_LABEL[] = "clint";
const char MERCHANT_ROBIN_LABEL[] = "robin";
const std::vector<std::string> MERCHANT_LABELS = {MERCHANT_PIERRE_LABEL, MERCHANT_MARNIE_LABEL,
                                                  MERCHANT_CLINT_LABEL, MERCHANT_ROBIN_LABEL};

struct EntitySpawn {
    EntityKind kind = EntityKind::SPAWN_POINT;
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

bool is_flamethrower_label(const std::string& label);

#endif  // ENTITY_SPAWN_H
