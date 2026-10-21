#include "map_scene.h"

#include <QPen>

MapScene::MapScene(uint8_t tileSize, uint8_t rows, uint8_t cols, QObject *parent)
    : QGraphicsScene(parent), map_tileSize(tileSize), map_rows(rows), map_cols(cols) {
    setSceneRect(0, 0, cols * tileSize, rows * tileSize);
    setBackgroundBrush(QColor(40, 40, 40));
    create_grid_map();
}

void MapScene::create_grid_map() {
    const QPen pen(QColor(0, 0, 0, 80), 0);
    for (int row = 0; row < map_rows; ++row) {
        for (int col = 0; col < map_cols; ++col) {
            addRect(col * map_tileSize, row * map_tileSize, map_tileSize, map_tileSize,
                    pen, Qt::white);
        }
    }
}
