#ifndef ASSETS_INFO_H
#define ASSETS_INFO_H

#include <QString>
#include <optional>

#include "map/entity_spawn.h"
#include "map/zone.h"

const int SOURCE_TILE_SIZE = 16;

enum class Collision { NONE, CELL, BASE, FULL };

struct EntityInfo {
    EntityKind kind;
    QString label;
};

struct AssetInfo {
    Collision collision = Collision::NONE;
    TileLayer layer = TileLayer::FOREGROUND;
    std::optional<EntityInfo> entity;
};

AssetInfo get_asset_info(const QString& asset_type);

QString npc_label(const QString& asset_id);

QString label_from_file_name(const QString& asset_id);

bool is_zone_category(const QString& asset_path);

bool shows_general_assets(ZoneType zone);

bool belongs_to_zone(const QString& asset_path, ZoneType zone);

uint8_t footprint_cells(int pixels);

#endif  // ASSETS_INFO_H
