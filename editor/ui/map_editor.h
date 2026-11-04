#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QMainWindow>
#include <QPixmap>

#include <memory>
#include <optional>
#include <vector>

#include "map/map.h"
#include "model/assets_info.h"
#include "tools/map_painter.h"
#include "tools/paint_tool.h"

class QButtonGroup;
class QCloseEvent;
class QGraphicsView;
class QHBoxLayout;
class QSpinBox;
class QToolButton;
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
    void on_resize_clicked();
    void on_save_clicked();

private:
    struct SelectedAsset {
        QString id;
        QPixmap pixmap;
        AssetInfo info;
    };

    MapScene *map_scene;
    QGraphicsView *view;
    AssetsSet *assetsSet;
    QSpinBox *width_spin;
    QSpinBox *height_spin;

    Map map;
    uint16_t current_zone_id = 0;
    std::optional<SelectedAsset> selected_asset;
    std::vector<std::unique_ptr<PaintTool>> tools;
    PaintTool *active_tool = nullptr;

    Zone &current_zone();
    void create_zones();
    void select_zone(uint16_t zone_id);
    void draw_current_zone();
    bool is_object_in_bounds(int row, int col, uint8_t footprint_w, uint8_t footprint_h);

    bool confirm_invalid_save(const std::vector<std::string> &errors);

    void create_assets_set();
    QWidget *create_top_toolbar();
    QWidget *create_mode_toolbar();
    QToolButton *add_tool(QHBoxLayout *layout, QButtonGroup *group, const QString &name,
                          std::unique_ptr<PaintTool> tool);
    void connect_scene_to_tools();

    // MapPainter
    void paint_cell(int row, int col) override;
    void erase_cell(int row, int col) override;
    void clear_cell(int row, int col) override;
};

#endif // MAP_EDITOR_H
