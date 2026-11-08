#ifndef ASSETS_SET_H
#define ASSETS_SET_H

#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QListWidget>
#include <QRect>
#include <QTabWidget>
#include <optional>

#include "model/assets_info.h"

static constexpr int SOURCE_TILE_SIZE = 16;

class AssetsSet: public QTabWidget {
    Q_OBJECT

public:
    struct Asset {
        QPixmap pixmap;
        AssetInfo info;
    };

    AssetsSet(const QString& assets_path, int map_tile_size, QWidget* parent = nullptr);

    std::optional<Asset> find_asset(const QString& id) const;

signals:
    void asset_selected(const QString& id, const QPixmap& tile, const AssetInfo& info);

private slots:
    void on_item_clicked(QListWidgetItem* item);

private:
    struct Sprite {
        QString name;
        QRect rect;
    };

    QString assets_path;
    qreal icon_scale;
    QHash<QString, Asset> assets_by_id;
    QHash<QString, Collision> collision_by_id;

    void load_collisions();
    void load_assets();
    QListWidget* create_tab(const QString& category);
    void add_asset(QListWidget* list, const QString& id, const QPixmap& asset,
                   const AssetInfo& info);
    void add_asset_set(QListWidget* list, const QString& id, const QPixmap& set,
                       const AssetInfo& info, const QList<Sprite>& sprites);
    QList<Sprite> load_sprites(const QFileInfo& set_file, const QSize& set_size);
    bool is_empty_asset(const QPixmap& asset);
};

#endif  // ASSETS_SET_H
