#include "ui/map_editor.h"

#include "ui/map_scene.h"
#include "ui/assets_set.h"
#include "tools/brush_tool.h"
#include "tools/bucket_tool.h"
#include "tools/eraser_tool.h"

#include <QActionGroup>
#include <QCloseEvent>
#include <QDockWidget>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

MapEditor::MapEditor(QWidget *parent): QMainWindow(parent) {
    setWindowTitle("Editor de Mapas");
    this->setFixedSize(1680, 920);

    map_scene = new MapScene(32, MAP_HEIGHT, MAP_WIDTH, this);
    view = new QGraphicsView(map_scene, this);
    view->setAlignment(Qt::AlignCenter);
    setCentralWidget(view);

    create_assets_set();

    connect(assetsSet, &AssetsSet::asset_selected, this, &MapEditor::on_asset_selected);
}

QWidget *MapEditor::create_mode_toolbar() {
    auto *toolbar = new QWidget(this);
    auto *layout = new QHBoxLayout(toolbar);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *group = new QActionGroup(this);
    group->setExclusive(true);

    // La primera herramienta agregada queda activa por defecto
    add_tool(layout, group, "Pincel", std::make_unique<BrushTool>(*this));
    add_tool(layout, group, "Balde", std::make_unique<BucketTool>(*map_scene, *this));
    add_tool(layout, group, "Goma", std::make_unique<EraserTool>(*map_scene, *this));
    return toolbar;
}

void MapEditor::add_tool(QHBoxLayout *layout, QActionGroup *group, const QString &name,
                         std::unique_ptr<PaintTool> tool) {
    PaintTool *tool_ptr = tool.get();
    tools.push_back(std::move(tool));

    auto *action = new QAction(name, this);
    action->setCheckable(true);
    group->addAction(action);
    connect(action, &QAction::triggered, this, [this, tool_ptr]() {
        map_scene->set_tool(tool_ptr);
    });

    // Los botones se reparten el ancho de la barra
    auto *button = new QToolButton(layout->parentWidget());
    button->setDefaultAction(action);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    layout->addWidget(button);

    if (tools.size() == 1) {
        action->setChecked(true);
        map_scene->set_tool(tool_ptr);
    }
}

void MapEditor::create_assets_set() {
    assetsSet = new AssetsSet(ASSETS_DIR, this);

    auto *panel = new QWidget(this);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(create_mode_toolbar());
    layout->addWidget(new QLabel("Assets", panel));
    layout->addWidget(assetsSet);

    auto *dock = new QDockWidget(this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setTitleBarWidget(new QWidget(dock));
    dock->setMinimumWidth(400);
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MapEditor::on_asset_selected(const QString &id, const QPixmap &pixmap, const AssetInfo &info) {
    selected_asset = SelectedAsset{id, pixmap, info};
}

void MapEditor::paint_cell(int row, int col) {
    if (!selected_asset) {
        return;
    }

    Tile &tile = map.tiles[row][col];
    const AssetInfo &info = selected_asset->info;
    if (info.layer == LayerType::BACKGROUND) {
        tile.ground = selected_asset->id.toStdString();
    } else {
        tile.object = selected_asset->id.toStdString();
        tile.collidable = info.collidable;
    }
    map_scene->set_tile(row, col, info.layer, selected_asset->pixmap);
}

void MapEditor::erase_cell(int row, int col) {
    Tile &tile = map.tiles[row][col];
    
    if (!tile.object.empty()) {
        tile.object.clear();
        tile.collidable = false;
        map_scene->clear_tile(row, col, LayerType::FOREGROUND);

    } else if (!tile.ground.empty()) {
        tile.ground.clear();
        map_scene->clear_tile(row, col, LayerType::BACKGROUND);
    }
}

void MapEditor::clear_cell(int row, int col) {
    Tile &tile = map.tiles[row][col];
    tile.ground.clear();
    tile.object.clear();
    tile.collidable = false;
    map_scene->clear_tile(row, col, LayerType::BACKGROUND);
    map_scene->clear_tile(row, col, LayerType::FOREGROUND);
}

void MapEditor::closeEvent(QCloseEvent *event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
