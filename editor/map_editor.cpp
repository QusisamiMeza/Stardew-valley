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
}

void MapEditor::create_assets_set() {
    assetsSet = new AssetsSet(ASSETS_DIR, this);

    auto *dock = new QDockWidget("Assets", this);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
    dock->setMinimumWidth(400);
    dock->setWidget(assetsSet);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MapEditor::closeEvent(QCloseEvent *event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
