#ifndef ENTITY_SPAWN_H
#define ENTITY_SPAWN_H

#include <cstdint>
#include <string>

enum class EntityKind : uint8_t {
    BED = 0,
    SPAWN_POINT,
    PORTAL,
    NPC,
};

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

#endif  // ENTITY_SPAWN_H
