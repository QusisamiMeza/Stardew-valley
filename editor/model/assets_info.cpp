#include "model/assets_info.h"

#include <QList>
#include <QMap>
#include <QPair>
#include <algorithm>

const QString NPC_FILE_PREFIX = "NPC_";

const QMap<ZoneType, QString> ZONE_ASSET_FOLDERS = {
        {ZoneType::FARM, "farm"},       {ZoneType::HOUSE, "cabin"},
        {ZoneType::BARN, "barn"},       {ZoneType::TOWN, "town"},
        {ZoneType::DUNGEON, "dungeon"}, {ZoneType::COMMUNITY_CENTER, "community_center"},
};

const QList<QPair<QString, AssetInfo>> ASSETS_INFO = {
        {"ground", {Collision::NONE, TileLayer::BACKGROUND}},
        {"farm/ground", {Collision::NONE, TileLayer::BACKGROUND}},
        {"farm/objects", {Collision::CELL, TileLayer::FOREGROUND}},
        {"farm/buildings", {Collision::FULL, TileLayer::FOREGROUND}},
        {"barn/wall", {Collision::CELL, TileLayer::WALL}},
        {"barn/floor", {Collision::NONE, TileLayer::BACKGROUND}},
        {"barn/objects", {Collision::CELL, TileLayer::FOREGROUND}},
        {"cabin/wall", {Collision::CELL, TileLayer::WALL}},
        {"cabin/floor", {Collision::NONE, TileLayer::BACKGROUND}},
        {"cabin/bed", {Collision::FULL, TileLayer::FOREGROUND, EntityInfo{EntityKind::BED, ""}}},
        {"town/ground", {Collision::NONE, TileLayer::BACKGROUND}},
        {"town/objects", {Collision::CELL, TileLayer::FOREGROUND}},
        {"town/buildings", {Collision::FULL, TileLayer::FOREGROUND}},
        {"town/NPCs", {Collision::CELL, TileLayer::FOREGROUND, EntityInfo{EntityKind::NPC, ""}}},
        {"dungeon/ground", {Collision::NONE, TileLayer::BACKGROUND}},
        {"dungeon/wall", {Collision::CELL, TileLayer::WALL}},
        {"dungeon/portals",
         {Collision::NONE, TileLayer::FOREGROUND, EntityInfo{EntityKind::PORTAL, ""}}},
        {"dungeon/traps",
         {Collision::NONE, TileLayer::FOREGROUND, EntityInfo{EntityKind::TRAP, ""}}},
        {"dungeon/chest",
         {Collision::CELL, TileLayer::FOREGROUND,
          EntityInfo{EntityKind::CHEST, QString::fromStdString(CHEST_LABEL)}}},
        {"community_center/ground", {Collision::NONE, TileLayer::BACKGROUND}},
        {"community_center/wall", {Collision::CELL, TileLayer::WALL}},
        {"community_center/objects", {Collision::CELL, TileLayer::FOREGROUND}},
        {"community_center/decoration", {Collision::NONE, TileLayer::DECORATION}},
        {"community_center/bundles",
         {Collision::CELL, TileLayer::FOREGROUND, EntityInfo{EntityKind::BUNDLE, ""}}},
};

AssetInfo get_asset_info(const QString& asset_type) {
    for (const auto& [prefix, info]: ASSETS_INFO) {
        if (asset_type == prefix || asset_type.startsWith(prefix + "/")) {
            return info;
        }
    }

    return {Collision::NONE, TileLayer::BACKGROUND};
}

QString npc_label(const QString& asset_id) {
    QString name = asset_id.section('/', -1).section('.', 0, 0);
    if (name.startsWith(NPC_FILE_PREFIX, Qt::CaseInsensitive)) {
        name.remove(0, NPC_FILE_PREFIX.size());
    }

    return name.toLower();
}

QString label_from_file_name(const QString& asset_id) {
    return asset_id.section('/', -1).section('.', 0, 0);
}

bool is_zone_category(const QString& asset_path) {
    return ZONE_ASSET_FOLDERS.values().contains(asset_path.section('/', 0, 0));
}

bool shows_general_assets(ZoneType zone) {
    return zone == ZoneType::FARM || zone == ZoneType::TOWN;
}

bool belongs_to_zone(const QString& asset_path, ZoneType zone) {
    if (!is_zone_category(asset_path)) {
        return shows_general_assets(zone);
    }

    return asset_path.section('/', 0, 0) == ZONE_ASSET_FOLDERS.value(zone);
}

uint8_t footprint_cells(int pixels) {
    const int cells = (pixels + SOURCE_TILE_SIZE - 1) / SOURCE_TILE_SIZE;
    return uint8_t(std::clamp(cells, 1, int(MAX_FOOTPRINT)));
}
