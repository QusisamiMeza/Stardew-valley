#ifndef MAP_EDITOR_WINDOW_H
#define MAP_EDITOR_WINDOW_H

#include <QMainWindow>
#include <QPixmap>
#include <memory>
#include <vector>

#include "model/assets_info.h"
#include "model/map_editor.h"
#include "tools/enemy_spawn_placer.h"
#include "tools/entity_placer.h"
#include "tools/map_painter.h"
#include "tools/paint_tool.h"
#include "tools/portal_creator.h"
#include "tools/tool_selector.h"
#include "ui/editor_dialogs.h"
#include "ui/map_scene.h"
#include "ui/zone_view.h"

class QButtonGroup;
class QCloseEvent;
class QGraphicsView;
class QHBoxLayout;
class QSpinBox;
class QToolButton;
class AssetsSet;
class SelectedAssetPreview;

class MapEditorWindow: public QMainWindow {
    Q_OBJECT

public:
    explicit MapEditorWindow(const QString& map_path, QWidget* parent = nullptr);

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent* event) override;

    // cppcheck-suppress unknownMacro
private slots:
    void on_asset_selected(const QString& id, const QPixmap& pixmap, const AssetInfo& info);
    void on_resize_clicked();
    void on_save_clicked();

private:
    enum ToolId { BRUSH, BUCKET, ERASER, ENTITY, PORTAL, ENEMY_SPAWN };

    MapScene* map_scene;
    QGraphicsView* view;
    AssetsSet* assets_set;
    SelectedAssetPreview* selected_asset_preview;
    QSpinBox* width_spin;
    QSpinBox* height_spin;
    EditorDialogs dialogs;

    MapEditor editor;
    PortalCreator portal_creator;
    EntityPlacer entity_placer;
    EnemySpawnPlacer enemy_spawn_placer;
    std::unique_ptr<ZoneView> zone_view;
    std::unique_ptr<MapPainter> map_painter;
    ToolSelector tool_selector;

    void load_map(const QString& map_path);
    void select_zone(uint16_t zone_id);
    void save_zone_images(const QString& map_path) const;

    void create_assets_set();
    QWidget* create_top_toolbar();
    QWidget* create_mode_toolbar();
    void switch_tool_for_asset(const AssetInfo& info, QToolButton* brush, QToolButton* eraser,
                               QButtonGroup* group);
    QToolButton* add_tool(QHBoxLayout* layout, QButtonGroup* group, const QString& name, ToolId id,
                          std::unique_ptr<PaintTool> tool);
    void select_tool(QButtonGroup* group, int id);
    void connect_scene_to_tools();
    void connect_portal_creator();
    void connect_editor();
};

#endif  // MAP_EDITOR_WINDOW_H
