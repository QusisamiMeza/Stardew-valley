#ifndef ASSETS_SET_H
#define ASSETS_SET_H

#include <QTabWidget>
#include <QListWidget>

#include "model/assets_info.h"

class AssetsSet : public QTabWidget
{
    Q_OBJECT

public:
    static constexpr int SOURCE_TILE_SIZE = 16;
    static constexpr int ICON_SIZE = 32;

    explicit AssetsSet(const QString &assets_path, QWidget *parent = nullptr);

signals:
    void asset_selected(const QString &id, const QPixmap &tile, const AssetInfo &info);

private slots:
    void on_item_clicked(QListWidgetItem *item);

private:
    QString assets_path;

    void load_assets();
    QListWidget *create_tab(const QString &category);
    void add_asset(QListWidget *list, const QString &id, const QPixmap &asset, const AssetInfo &info);
    void add_asset_set(QListWidget *list, const QString &id, const QPixmap &set, const AssetInfo &info);
    bool is_empty_asset(const QPixmap &asset);
};

#endif // ASSETS_SET_H
