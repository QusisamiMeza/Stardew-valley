#ifndef ASSETS_INFO_H
#define ASSETS_INFO_H

#include <QString>
#include <optional>

#include "map/entity_spawn.h"
#include "map/zone.h"

const int SOURCE_TILE_SIZE = 16;

enum class AssetType { GROUND, OBJECT, ENTITY };

enum class Collision { NONE, CELL, BASE, FULL };

struct EntityInfo {
    EntityKind kind;
    QString label;
};

struct AssetInfo {
    AssetType type;
    Collision collision = Collision::NONE;
    TileLayer layer = TileLayer::FOREGROUND;
    std::optional<EntityInfo> entity;
};

AssetInfo get_asset_info(const QString& asset_type);

QString npc_label(const QString& asset_id);

bool belongs_to_zone(const QString& asset_path, ZoneType zone);

uint8_t footprint_cells(int pixels);

#endif  // ASSETS_INFO_H
