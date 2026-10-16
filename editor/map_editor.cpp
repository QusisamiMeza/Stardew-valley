#include "map_editor.h"

#include "map_scene.h"

#include <QCloseEvent>
#include <QGraphicsView>

MapEditor::MapEditor(QWidget *parent): QMainWindow(parent) {
    setWindowTitle("Editor de Mapa");
    this->setFixedSize(1680, 920);

    scene = new MapScene(this);
    view = new QGraphicsView(scene, this);
    view->setAlignment(Qt::AlignCenter);
    setCentralWidget(view);
}

void MapEditor::closeEvent(QCloseEvent *event) {
    emit closed();
    QMainWindow::closeEvent(event);
}
