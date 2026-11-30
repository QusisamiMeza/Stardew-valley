#include "entity_spawn.h"

#include <algorithm>
#include <map>
#include <stdexcept>

const std::map<EntityKind, const char*> ENTITY_KIND_NAMES = {
        {EntityKind::SPAWN_POINT, "spawn"}, {EntityKind::PORTAL, "portal"},
        {EntityKind::NPC, "npc"},           {EntityKind::CHEST, "chest"},
        {EntityKind::BUNDLE, "bundle"},     {EntityKind::TRAP, "trap"},
};

const std::map<std::string, EntityKind> ENTITY_KIND_BY_NAME = {
        {"spawn", EntityKind::SPAWN_POINT}, {"portal", EntityKind::PORTAL},
        {"npc", EntityKind::NPC},           {"chest", EntityKind::CHEST},
        {"bundle", EntityKind::BUNDLE},     {"trap", EntityKind::TRAP},
};

const char* entity_kind_name(EntityKind kind) {
    auto it = ENTITY_KIND_NAMES.find(kind);
    if (it != ENTITY_KIND_NAMES.end()) {
        return it->second;
    }

    throw std::invalid_argument("entity_kind_name: EntityKind desconocido");
}

bool entity_kind_from_name(const std::string& name, EntityKind& kind) {
    auto it = ENTITY_KIND_BY_NAME.find(name);
    if (it != ENTITY_KIND_BY_NAME.end()) {
        kind = it->second;
        return true;
    }

    return false;
}

bool is_solid_entity(EntityKind kind) {
    return kind == EntityKind::NPC || kind == EntityKind::CHEST || kind == EntityKind::BUNDLE;
}

bool is_flamethrower_label(const std::string& label) {
    return std::find(TRAP_FLAMETHROWER_LABELS.begin(), TRAP_FLAMETHROWER_LABELS.end(), label) !=
           TRAP_FLAMETHROWER_LABELS.end();
}
