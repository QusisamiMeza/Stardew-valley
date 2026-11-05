#ifndef ASSETS_INFO_H
#define ASSETS_INFO_H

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

// Qué parte del asset colisiona: nada, la fila de la base (ancho del sprite × 1) o todo el sprite
enum class Collision {
    NONE,
    BASE,
    FULL
};

struct AssetInfo {
    AssetType type;
    Collision collision = Collision::NONE;
    LayerType layer = LayerType::FOREGROUND;
};

AssetInfo get_asset_info(const QString &asset_type);

#endif // ASSETS_INFO_H
