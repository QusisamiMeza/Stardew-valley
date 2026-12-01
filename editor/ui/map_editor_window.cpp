#include "ui/map_editor_window.h"

#include <QAbstractButton>
#include <QAction>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <string>
#include <utility>

#include "map/map_parser.h"
#include "map/map_writer.h"
#include "tools/brush_tool.h"
#include "tools/bucket_tool.h"
#include "tools/enemy_spawn_tool.h"
#include "tools/entity_tool.h"
#include "tools/eraser_tool.h"
#include "tools/player_spawn_tool.h"
#include "tools/portal_tool.h"
#include "ui/assets_set.h"
#include "ui/selected_asset_preview.h"
#include "ui/world_image_exporter.h"
#include "ui/zone_names.h"

const uint16_t MAX_MAP_SIZE = 128;
const uint8_t MAP_TILE_SIZE = 24;

MapEditorWindow::MapEditorWindow(const QString& map_path, QWidget* parent):
        QMainWindow(parent),
        dialogs(*this),
        portal_creator(editor, dialogs),
        entity_placer(editor, dialogs),
        enemy_spawn_placer(editor),
        player_spawn_placer(editor, dialogs) {
    setWindowTitle("Editor de Mapas");
    this->setMinimumSize(1680, 920);

    load_map(map_path);

    const Zone& zone = editor.current_zone();
    map_scene = new MapScene(MAP_TILE_SIZE, zone.height(), zone.width(), this);
    assets_set = new AssetsSet(ASSETS_DIR, MAP_TILE_SIZE, this);
    zone_view = std::make_unique<ZoneView>(*map_scene, *assets_set, editor);
    map_painter = std::make_unique<MapPainter>(editor, *map_scene, entity_placer);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_top_toolbar());

    view = new QGraphicsView(map_scene, central);
    view->setAlignment(Qt::AlignCenter);
    layout->addWidget(view);
    setCentralWidget(central);

    create_assets_set();
    connect_scene_to_tools();
    connect_portal_creator();
    connect_editor();

    connect(assets_set, &AssetsSet::asset_selected, this, &MapEditorWindow::on_asset_selected);

    zone_view->show_current_zone();
}

void MapEditorWindow::load_map(const QString& map_path) {
    if (map_path.isEmpty()) {
        editor.create_zones();
        return;
    }

    try {
        editor.load(map_path);
    } catch (const MapParseError& error) {
        dialogs.show_error("Editar mapa",
                           QString("No se pudo cargar el mapa:\n%1\n\nSe va a crear un mapa nuevo.")
                                   .arg(error.what()));
        editor.create_zones();
    }
}

void MapEditorWindow::connect_scene_to_tools() {
    connect(map_scene, &MapScene::cell_pressed, this,
            [this](int row, int col, Qt::MouseButton button) {
                tool_selector.press(row, col, button);
            });
    connect(map_scene, &MapScene::cell_moved, this,
            [this](int row, int col, Qt::MouseButtons buttons) {
                tool_selector.move(row, col, buttons);
            });
    connect(map_scene, &MapScene::mouse_released, this,
            [this](Qt::MouseButton button) { tool_selector.release(button); });
}

void MapEditorWindow::connect_editor() {
    connect(&editor, &MapEditor::zone_changed, this, [this]() { zone_view->show_current_zone(); });
    connect(&editor, &MapEditor::tile_changed, this,
            [this](int row, int col, TileLayer layer) { zone_view->update_tile(row, col, layer); });
    connect(&editor, &MapEditor::entity_changed, this,
            [this](int row, int col) { zone_view->update_entity(row, col); });
    connect(&editor, &MapEditor::portal_changed, this,
            [this](int row, int col) { zone_view->update_portal(row, col); });
}

void MapEditorWindow::connect_portal_creator() {
    connect(&portal_creator, &PortalCreator::zone_requested, this, [this](uint16_t zone_id) {
        auto* combo = findChild<QComboBox*>();
        combo->setCurrentIndex(combo->findData(zone_id));
    });

    connect(&portal_creator, &PortalCreator::creation_ended, this,
            [this]() { findChild<QButtonGroup*>()->checkedButton()->click(); });

    connect(&portal_creator, &PortalCreator::zone_selection_locked, this,
            [this](bool locked) { findChild<QComboBox*>()->setEnabled(!locked); });
}

QWidget* MapEditorWindow::create_top_toolbar() {
    auto* toolbar = new QToolBar(this);

    width_spin = new QSpinBox(toolbar);
    width_spin->setRange(NEW_ZONE_WIDTH, MAX_MAP_SIZE);
    width_spin->setValue(editor.current_zone().width());

    height_spin = new QSpinBox(toolbar);
    height_spin->setRange(NEW_ZONE_HEIGHT, MAX_MAP_SIZE);
    height_spin->setValue(editor.current_zone().height());

    auto* resize_button = new QPushButton("Redimensionar", toolbar);
    connect(resize_button, &QPushButton::clicked, this, &MapEditorWindow::on_resize_clicked);

    auto* save_button = new QPushButton("Guardar Mapa", toolbar);
    connect(save_button, &QPushButton::clicked, this, &MapEditorWindow::on_save_clicked);

    auto* zone_combo = new QComboBox(toolbar);
    for (const Zone& zone: editor.map().zones()) {
        zone_combo->addItem(zone_name(zone), zone.id());
    }
    connect(zone_combo, &QComboBox::currentIndexChanged, this, [this, zone_combo](int index) {
        select_zone(uint16_t(zone_combo->itemData(index).toUInt()));
    });

    tool_selector.add(PORTAL, std::make_unique<PortalTool>(portal_creator));

    auto* portal_button = new QPushButton("Crear Portal", toolbar);
    portal_button->setObjectName("portal_button");
    portal_button->setEnabled(editor.can_create_portals());
    connect(portal_button, &QPushButton::clicked, this, [this]() { tool_selector.select(PORTAL); });

    tool_selector.add(ENEMY_SPAWN, std::make_unique<EnemySpawnTool>(enemy_spawn_placer));

    auto* enemy_spawn_button = new QPushButton("Enemigos", toolbar);
    enemy_spawn_button->setObjectName("enemy_spawn_button");
    connect(enemy_spawn_button, &QPushButton::clicked, this,
            [this]() { tool_selector.select(ENEMY_SPAWN); });

    tool_selector.add(PLAYER_SPAWN, std::make_unique<PlayerSpawnTool>(player_spawn_placer));

    auto* player_spawn_button = new QPushButton("Spawn", toolbar);
    player_spawn_button->setObjectName("player_spawn_button");
    connect(player_spawn_button, &QPushButton::clicked, this,
            [this]() { tool_selector.select(PLAYER_SPAWN); });

    // Ocupa el espacio libre para dejar el botón de guardar en la otra punta
    auto* spacer = new QWidget(toolbar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    toolbar->addWidget(new QLabel("Zona: ", toolbar));
    toolbar->addWidget(zone_combo);
    toolbar->addWidget(portal_button);
    // Con addWidget, la visibilidad se maneja desde la acción que lo contiene
    QAction* enemy_spawn_action = toolbar->addWidget(enemy_spawn_button);
    enemy_spawn_action->setObjectName("enemy_spawn_action");
    enemy_spawn_action->setVisible(editor.can_place_enemy_spawns());
    QAction* player_spawn_action = toolbar->addWidget(player_spawn_button);
    player_spawn_action->setObjectName("player_spawn_action");
    player_spawn_action->setVisible(editor.can_place_player_spawn());
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel("Ancho: ", toolbar));
    toolbar->addWidget(width_spin);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel("Alto: ", toolbar));
    toolbar->addWidget(height_spin);
    toolbar->addSeparator();
    toolbar->addWidget(resize_button);
    toolbar->addWidget(spacer);
    toolbar->addWidget(save_button);
    return toolbar;
}

QWidget* MapEditorWindow::create_mode_toolbar() {
    auto* toolbar = new QWidget(this);
    auto* layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* group = new QButtonGroup(toolbar);

    QToolButton* brush =
            add_tool(layout, group, "Pincel", BRUSH, std::make_unique<BrushTool>(*map_painter));
    add_tool(layout, group, "Balde", BUCKET,
             std::make_unique<BucketTool>(*map_scene, *map_painter));
    add_tool(layout, group, "Goma", ERASER, std::make_unique<EraserTool>(*map_scene, *map_painter));

    tool_selector.add(ENTITY, std::make_unique<EntityTool>(entity_placer));

    connect(assets_set, &AssetsSet::asset_selected, this,
            [this, brush](const QString&, const QPixmap&, const AssetInfo& info) {
                switch_tool_for_asset(info, brush);
            });

    brush->click();
    return toolbar;
}

void MapEditorWindow::switch_tool_for_asset(const AssetInfo& info, QToolButton* brush) {
    if (info.entity) {
        tool_selector.select(ENTITY);
        return;
    }

    if (tool_selector.active_id() != BUCKET) {
        brush->click();
    }
}

QToolButton* MapEditorWindow::add_tool(QHBoxLayout* layout, QButtonGroup* group,
                                       const QString& name, ToolId id,
                                       std::unique_ptr<PaintTool> tool) {
    tool_selector.add(id, std::move(tool));

    auto* button = new QToolButton(layout->parentWidget());
    button->setText(name);
    button->setCheckable(true);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    group->addButton(button, id);
    layout->addWidget(button);

    connect(button, &QToolButton::clicked, this, [this, group, id]() { select_tool(group, id); });

    return button;
}

void MapEditorWindow::select_tool(QButtonGroup* group, int id) {
    tool_selector.select(id);
    if (QAbstractButton* button = group->button(tool_selector.active_id())) {
        button->setChecked(true);
    }
}

void MapEditorWindow::create_assets_set() {
    assets_set->show_zone_assets(editor.current_zone().type());

    auto* panel = new QWidget(this);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_mode_toolbar());

    selected_asset_preview = new SelectedAssetPreview(panel);
    connect(assets_set, &AssetsSet::asset_selected, selected_asset_preview,
            [this](const QString&, const QPixmap& pixmap, const AssetInfo&) {
                selected_asset_preview->show_asset(pixmap);
            });
    layout->addWidget(selected_asset_preview);

    layout->addWidget(new QLabel("Assets", panel));
    layout->addWidget(assets_set);

    auto* dock = new QDockWidget(this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setTitleBarWidget(new QWidget(dock));
    dock->setMinimumWidth(450);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MapEditorWindow::on_asset_selected(const QString& id, const QPixmap& pixmap,
                                        const AssetInfo& info) {
    editor.select_asset(id, pixmap, info);
}

void MapEditorWindow::select_zone(uint16_t zone_id) {
    editor.select_zone(zone_id);
    const Zone& zone = editor.current_zone();

    width_spin->setValue(zone.width());
    height_spin->setValue(zone.height());

    findChild<QPushButton*>("portal_button")->setEnabled(editor.can_create_portals());

    // El botón "Enemigos" solo se ve en los niveles 1 a 10; si su herramienta quedaba activa en
    // una zona donde se oculta, se vuelve a la herramienta marcada
    findChild<QAction*>("enemy_spawn_action")->setVisible(editor.can_place_enemy_spawns());
    if (!editor.can_place_enemy_spawns() && tool_selector.active_id() == ENEMY_SPAWN) {
        findChild<QButtonGroup*>()->checkedButton()->click();
    }

    // Lo mismo con el botón "Spawn", que solo se ve en la granja
    findChild<QAction*>("player_spawn_action")->setVisible(editor.can_place_player_spawn());
    if (!editor.can_place_player_spawn() && tool_selector.active_id() == PLAYER_SPAWN) {
        findChild<QButtonGroup*>()->checkedButton()->click();
    }

    assets_set->show_zone_assets(zone.type());
    selected_asset_preview->clear();
}

void MapEditorWindow::on_resize_clicked() {
    editor.resize_current_zone(uint16_t(width_spin->value()), uint16_t(height_spin->value()));
}

void MapEditorWindow::on_save_clicked() {
    editor.complete_dungeon_portals();
    const std::vector<std::string> errors = editor.validation_errors();
    if (!errors.empty()) {
        dialogs.show_validation_errors(errors);
        return;
    }

    const QString path = dialogs.ask_save_path();
    if (path.isEmpty()) {
        return;
    }

    try {
        editor.save(path);
    } catch (const MapWriteError& error) {
        dialogs.show_error("Guardar mapa",
                           QString("No se pudo guardar el mapa:\n%1").arg(error.what()));
        return;
    }

    try {
        WorldImageExporter(editor, *assets_set).export_world(path);
    } catch (const MapWriteError& error) {
        dialogs.show_error("Mapa general",
                           QString("No se pudo guardar el mapa general:\n%1").arg(error.what()));
    }

    dialogs.show_message("Éxito", "¡Mapa guardado correctamente!");
}

void MapEditorWindow::closeEvent(QCloseEvent* event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
