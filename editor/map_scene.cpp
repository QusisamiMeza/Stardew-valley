#include "map_scene.h"

#include <QPen>

MapScene::MapScene(QObject *parent): QGraphicsScene(parent) {
    setSceneRect(0, 0, COLS * TILE_SIZE, ROWS * TILE_SIZE);
    setBackgroundBrush(QColor(40, 40, 40));
    create_grid_map();
}

void MapScene::create_grid_map() {
    const QPen pen(QColor(0, 0, 0, 80), 0);
    for (int row = 0; row < ROWS; ++row) {
        for (int col = 0; col < COLS; ++col) {
            addRect(col * TILE_SIZE, row * TILE_SIZE, TILE_SIZE, TILE_SIZE,
                    pen, Qt::white);
        }
    }
}
