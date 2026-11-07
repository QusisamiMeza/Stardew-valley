#ifndef ASSETS_INFO_H
#define ASSETS_INFO_H

#include <optional>

#include <QString>

#include "map/entity_spawn.h"

enum class AssetType {
    GROUND,
    OBJECT,
    ENTITY
};

enum class LayerType {
    BACKGROUND,
    FOREGROUND
};

enum class Collision {
    NONE,
    CELL,
    BASE,
    FULL
};

struct EntityInfo {
    EntityKind kind;
    QString label;
};

struct AssetInfo {
    AssetType type;
    Collision collision = Collision::NONE;
    LayerType layer = LayerType::FOREGROUND;
    std::optional<EntityInfo> entity;
};

AssetInfo get_asset_info(const QString &asset_type);

QString npc_label(const QString &asset_id);

#endif // ASSETS_INFO_H
