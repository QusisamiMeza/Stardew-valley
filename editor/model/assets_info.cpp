#include "model/assets_info.h"

#include <QList>
#include <QPair>

static const QList<QPair<QString, AssetInfo>> ASSETS_INFO = {
    {"ground", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
    {"farm/ground", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
    {"farm/objects", {AssetType::OBJECT, Collision::CELL, LayerType::FOREGROUND}},
    {"farm/house", {AssetType::OBJECT, Collision::FULL, LayerType::FOREGROUND}},
    {"farm/house_interior", {AssetType::ENTITY, Collision::FULL, LayerType::FOREGROUND}},
    {"town/buildings", {AssetType::OBJECT, Collision::FULL, LayerType::FOREGROUND}},
    {"town/ground", {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND}},
    {"town/objects", {AssetType::OBJECT, Collision::CELL, LayerType::FOREGROUND}},
    {"town/NPCs", {AssetType::ENTITY, Collision::CELL, LayerType::FOREGROUND}},
};

AssetInfo get_asset_info(const QString &asset_type) {
    for (const auto &[prefix, info] : ASSETS_INFO) {
        if (asset_type == prefix || asset_type.startsWith(prefix + "/")) {
            return info;
        }
    }

    return {AssetType::GROUND, Collision::NONE, LayerType::BACKGROUND};
}
