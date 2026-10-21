#ifndef ASSETS_INFO_H
#define ASSETS_INFO_H

#include <QMetaType>
#include <QString>

enum class AssetType {
    GROUND,
    OBJECT,
    ENTITY
};

enum class LayerType {
    BACKGROUND,
    FOREGROUND
};

struct AssetInfo {
    AssetType type;
    bool collidable = false;
    LayerType layer = LayerType::FOREGROUND;
};

AssetInfo get_asset_info(const QString &asset_type);

#endif // ASSETS_INFO_H
