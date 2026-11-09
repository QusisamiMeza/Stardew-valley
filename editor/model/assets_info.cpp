#include "model/assets_info.h"

#include <QList>
#include <QMap>
#include <QPair>

const QString NPC_FILE_PREFIX = "NPC_";

const QMap<ZoneType, QString> ZONE_ASSET_FOLDERS = {
        {ZoneType::FARM, "farm"},   {ZoneType::HOUSE, "cabin"},     {ZoneType::BARN, "barn"},
        {ZoneType::TOWN, "town"},   {ZoneType::DUNGEON, "dungeon"},
};

const QList<QPair<QString, AssetInfo>> ASSETS_INFO = {
        {"ground", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
        {"farm/ground", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
        {"farm/objects", {AssetType::OBJECT, Collision::CELL, LayerType::FOREGROUND}},
        {"farm/buildings", {AssetType::OBJECT, Collision::FULL, LayerType::FOREGROUND}},
        {"barn/wall", {AssetType::OBJECT, Collision::FULL, LayerType::FOREGROUND}},
        {"barn/floor", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
        {"barn/objects", {AssetType::OBJECT, Collision::CELL, LayerType::FOREGROUND}},
        {"cabin/wall", {AssetType::OBJECT, Collision::FULL, LayerType::FOREGROUND}},
        {"cabin/floor", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
        {"cabin/bed", {AssetType::ENTITY, Collision::FULL, LayerType::FOREGROUND, EntityInfo{EntityKind::BED, ""}}},
        {"town/ground", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
        {"town/objects", {AssetType::OBJECT, Collision::CELL, LayerType::FOREGROUND}},
        {"town/NPCs",
         {AssetType::ENTITY, Collision::CELL, LayerType::FOREGROUND,
          EntityInfo{EntityKind::NPC, ""}}},
};

AssetInfo get_asset_info(const QString& asset_type) {
    for (const auto& [prefix, info]: ASSETS_INFO) {
        if (asset_type == prefix || asset_type.startsWith(prefix + "/")) {
            return info;
        }
    }

    return {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND};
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
