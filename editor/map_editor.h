#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QMainWindow>
#include <QPixmap>

#include <optional>

#include "assets_info.h"
#include "map.h"

class QCloseEvent;
class QGraphicsView;
class MapScene;
class AssetsSet;

class MapEditor : public QMainWindow
{
    Q_OBJECT

public:
    explicit MapEditor(QWidget *parent = nullptr);

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void on_asset_selected(const QString &id, const QPixmap &pixmap, const AssetInfo &info);
    void on_cell_painted(int row, int col);
    void on_cell_erased(int row, int col);

private:
    struct SelectedAsset {
        QString id;
        QPixmap pixmap;
        AssetInfo info;
    };

    MapScene *map_scene;
    QGraphicsView *view;
    AssetsSet *assetsSet;

    Map map;
    std::optional<SelectedAsset> selected_asset;

    void create_assets_set();
};

#endif // MAP_EDITOR_H
