#include "model/assets_info.h"

#include <QList>
#include <QPair>

static const QList<QPair<QString, AssetInfo>> ASSETS_INFO = {
    {"farm/ground",  {AssetType::GROUND, false, LayerType::BACKGROUND}},
    {"farm/objects", {AssetType::OBJECT, true, LayerType::FOREGROUND}},
    {"farm/house",   {AssetType::OBJECT, true, LayerType::FOREGROUND}},
};

AssetInfo get_asset_info(const QString &asset_type) {
    for (const auto &[prefix, info] : ASSETS_INFO) {
        if (asset_type == prefix || asset_type.startsWith(prefix + "/")) {
            return info;
        }
    }
    
    return {AssetType::GROUND, false, LayerType::BACKGROUND};
}
