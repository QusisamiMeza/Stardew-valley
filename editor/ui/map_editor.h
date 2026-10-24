#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QMainWindow>
#include <QPixmap>

#include <memory>
#include <optional>
#include <vector>

#include "model/assets_info.h"
#include "model/map.h"
#include "tools/map_painter.h"
#include "tools/paint_tool.h"

class QActionGroup;
class QCloseEvent;
class QGraphicsView;
class QHBoxLayout;
class MapScene;
class AssetsSet;

class MapEditor : public QMainWindow, public MapPainter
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
    std::vector<std::unique_ptr<PaintTool>> tools;

    void create_assets_set();
    QWidget *create_mode_toolbar();
    void add_tool(QHBoxLayout *layout, QActionGroup *group, const QString &name,
                  std::unique_ptr<PaintTool> tool);

    // MapPainter
    void paint_cell(int row, int col) override;
    void erase_cell(int row, int col) override;
    void clear_cell(int row, int col) override;
};

#endif // MAP_EDITOR_H
