#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QMainWindow>
#include <QPixmap>
#include <memory>
#include <optional>
#include <vector>

#include "map/map.h"
#include "model/assets_info.h"
#include "model/dungeon_editor.h"
#include "tools/entity_placer.h"
#include "tools/map_painter.h"
#include "tools/paint_tool.h"
#include "tools/portal_creator.h"

class QButtonGroup;
class QCloseEvent;
class QGraphicsView;
class QHBoxLayout;
class QSpinBox;
class QToolButton;
class MapScene;
class AssetsSet;

class MapEditor: public QMainWindow, public MapPainter, public PortalCreator, public EntityPlacer {
    Q_OBJECT

public:
    explicit MapEditor(const QString& map_path, QWidget* parent = nullptr);

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void on_asset_selected(const QString& id, const QPixmap& pixmap, const AssetInfo& info);
    void on_resize_clicked();
    void on_save_clicked();

private:
    struct SelectedAsset {
        QString id;
        QPixmap pixmap;
        AssetInfo info;
    };

    MapScene* map_scene;
    QGraphicsView* view;
    AssetsSet* assetsSet;
    QSpinBox* width_spin;
    QSpinBox* height_spin;

    Map map;
    // Tiene una referencia a map: se declara después para que map ya esté construido
    DungeonEditor dungeon_editor;
    uint16_t current_zone_id = 0;
    std::optional<SelectedAsset> selected_asset;
    std::vector<std::unique_ptr<PaintTool>> tools;
    PaintTool* active_tool = nullptr;

    Zone& current_zone();
    const Zone& current_zone() const;
    void create_zones();
    void load_map(const QString& map_path);
    void select_zone(uint16_t zone_id);
    void draw_current_zone();
    void draw_zone(MapScene& scene, const Zone& zone) const;
    void save_zone_images(const QString& map_path) const;
    void draw_portals();
    void draw_entities();
    const EntitySpawn* entity_at(int row, int col) const;
    void remove_portal(int row, int col);
    void place_dungeon_portal(int row, int col);
    bool is_object_in_bounds(int row, int col, uint8_t footprint_w, uint8_t footprint_h);

    bool confirm_invalid_save(const std::vector<std::string>& errors);

    QString zone_name(const Zone& zone) const;
    QString map_name_from_file(const QString& path) const;

    bool is_selectable_portal_destination(const Zone& zone) const;

    void create_assets_set();
    QWidget* create_top_toolbar();
    QWidget* create_mode_toolbar();
    void switch_tool_for_asset(const AssetInfo& info, QToolButton* brush, QToolButton* eraser,
                               QButtonGroup* group, PaintTool* entity_tool);
    QToolButton* add_tool(QHBoxLayout* layout, QButtonGroup* group, const QString& name,
                          std::unique_ptr<PaintTool> tool);
    void select_tool(QButtonGroup* group, int id);
    int tool_index(const PaintTool* tool) const;
    void connect_scene_to_tools();

    // MapPainter
    void paint_cell(int row, int col) override;
    void erase_cell(int row, int col) override;
    void clear_cell(int row, int col) override;

    // PortalCreator
    uint16_t selected_zone_id() const override;
    std::optional<uint16_t> ask_destination_zone() override;
    void show_zone(uint16_t zone_id) override;
    bool is_walkable(int row, int col) const override;
    bool is_object_base(int row, int col) const override;
    bool has_portal(int row, int col) const override;
    void add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row,
                    int col) override;
    void end_portal_creation() override;
    bool confirm_cancel_portal() override;
    void show_message(const QString& title, const QString& text) override;
    void show_warning(const QString& title, const QString& text) override;

    // EntityPlacer
    void place_entity(int row, int col) override;
    void remove_entity(int row, int col) override;
};

#endif  // MAP_EDITOR_H
