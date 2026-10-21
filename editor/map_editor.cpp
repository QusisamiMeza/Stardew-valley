#include "map_editor.h"

#include "map_scene.h"
#include "assets_set.h"

#include <QCloseEvent>
#include <QDockWidget>
#include <QGraphicsView>

MapEditor::MapEditor(QWidget *parent): QMainWindow(parent) {
    setWindowTitle("Editor de Mapas");
    this->setFixedSize(1680, 920);

    map_scene = new MapScene(32, MAP_HEIGHT, MAP_WIDTH, this);
    view = new QGraphicsView(map_scene, this);
    view->setAlignment(Qt::AlignCenter);
    setCentralWidget(view);

    create_assets_set();

    connect(assetsSet, &AssetsSet::asset_selected, this, &MapEditor::on_asset_selected);
    connect(map_scene, &MapScene::cell_painted, this, &MapEditor::on_cell_painted);
    connect(map_scene, &MapScene::cell_erased, this, &MapEditor::on_cell_erased);
}

void MapEditor::create_assets_set() {
    assetsSet = new AssetsSet(ASSETS_DIR, this);

    auto *dock = new QDockWidget("Assets", this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setMinimumWidth(400);
    dock->setWidget(assetsSet);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MapEditor::on_asset_selected(const QString &id, const QPixmap &pixmap, const AssetInfo &info) {
    selected_asset = SelectedAsset{id, pixmap, info};
}

void MapEditor::on_cell_painted(int row, int col) {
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

void MapEditor::on_cell_erased(int row, int col) {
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

void MapEditor::closeEvent(QCloseEvent *event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
