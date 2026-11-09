#include "model/assets_info.h"

#include <QList>
#include <QMap>
#include <QPair>
#include <algorithm>

const QString NPC_FILE_PREFIX = "NPC_";

const QMap<ZoneType, QString> ZONE_ASSET_FOLDERS = {
        {ZoneType::FARM, "farm"},   {ZoneType::HOUSE, "cabin"},     {ZoneType::BARN, "barn"},
        {ZoneType::TOWN, "town"},   {ZoneType::DUNGEON, "dungeon"},
};

const QList<QPair<QString, AssetInfo>> ASSETS_INFO = {
        {"ground", {AssetType::GROUND, Collision::NONE, TileLayer::BACKGROUND}},
        {"farm/ground", {AssetType::GROUND, Collision::NONE, TileLayer::BACKGROUND}},
        {"farm/objects", {AssetType::OBJECT, Collision::CELL, TileLayer::FOREGROUND}},
        {"farm/buildings", {AssetType::OBJECT, Collision::FULL, TileLayer::FOREGROUND}},
        {"barn/wall", {AssetType::OBJECT, Collision::FULL, TileLayer::FOREGROUND}},
        {"barn/floor", {AssetType::GROUND, Collision::NONE, TileLayer::BACKGROUND}},
        {"barn/objects", {AssetType::OBJECT, Collision::CELL, TileLayer::FOREGROUND}},
        {"cabin/wall", {AssetType::OBJECT, Collision::FULL, TileLayer::FOREGROUND}},
        {"cabin/floor", {AssetType::GROUND, Collision::NONE, TileLayer::BACKGROUND}},
        {"cabin/bed", {AssetType::ENTITY, Collision::FULL, TileLayer::FOREGROUND, EntityInfo{EntityKind::BED, ""}}},
        {"town/ground", {AssetType::GROUND, Collision::NONE, TileLayer::BACKGROUND}},
        {"town/objects", {AssetType::OBJECT, Collision::CELL, TileLayer::FOREGROUND}},
        {"town/NPCs",
         {AssetType::ENTITY, Collision::CELL, TileLayer::FOREGROUND,
          EntityInfo{EntityKind::NPC, ""}}},
};

AssetInfo get_asset_info(const QString& asset_type) {
    for (const auto& [prefix, info]: ASSETS_INFO) {
        if (asset_type == prefix || asset_type.startsWith(prefix + "/")) {
            return info;
        }
    }

    return {AssetType::GROUND, Collision::NONE, TileLayer::BACKGROUND};
}

QString npc_label(const QString& asset_id) {
    QString name = asset_id.section('/', -1).section('.', 0, 0);
    if (name.startsWith(NPC_FILE_PREFIX, Qt::CaseInsensitive)) {
        name.remove(0, NPC_FILE_PREFIX.size());
    }

    return name.toLower();
}

bool belongs_to_zone(const QString& asset_path, ZoneType zone) {
    const QString folder = asset_path.section('/', 0, 0);
    return folder == ZONE_ASSET_FOLDERS.value(zone) || !ZONE_ASSET_FOLDERS.values().contains(folder);
}

uint8_t footprint_cells(int pixels) {
    const int cells = (pixels + SOURCE_TILE_SIZE - 1) / SOURCE_TILE_SIZE;
    return uint8_t(std::clamp(cells, 1, int(MAX_FOOTPRINT)));
}
