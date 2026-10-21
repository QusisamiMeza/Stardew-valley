#include "map_scene.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsSceneMouseEvent>
#include <QPen>

static constexpr qreal EMPTY_MAP_Z = 0;
static constexpr qreal BACKGROUND_Z = 1;
static constexpr qreal FOREGROUND_Z = 2;
static constexpr qreal GRID_LINES_Z = 3;

MapScene::MapScene(uint8_t tileSize, uint8_t rows, uint8_t cols, QObject *parent)
    : QGraphicsScene(parent), map_tileSize(tileSize), map_rows(rows), map_cols(cols),
      ground_items(rows * cols, nullptr), object_items(rows * cols, nullptr) {
    setSceneRect(0, 0, cols * tileSize, rows * tileSize);
    setBackgroundBrush(QColor(40, 40, 40));
    create_grid_map();
}

void MapScene::create_grid_map() {
    const int width = map_cols * map_tileSize;
    const int height = map_rows * map_tileSize;

    addRect(0, 0, width, height, Qt::NoPen, Qt::white)->setZValue(EMPTY_MAP_Z);

    const QPen pen(QColor(0, 0, 0, 80), 0);
    for (int col = 0; col <= map_cols; ++col) {
        const int x = col * map_tileSize;
        addLine(x, 0, x, height, pen)->setZValue(GRID_LINES_Z);
    }
    for (int row = 0; row <= map_rows; ++row) {
        const int y = row * map_tileSize;
        addLine(0, y, width, y, pen)->setZValue(GRID_LINES_Z);
    }
}

QGraphicsPixmapItem *&MapScene::item_at(int row, int col, LayerType layer) {
    auto &items = (layer == LayerType::BACKGROUND) ? ground_items : object_items;
    return items[row * map_cols + col];
}

void MapScene::set_tile(int row, int col, LayerType layer, const QPixmap &pixmap) {
    clear_tile(row, col, layer);

    const QPixmap scaled = pixmap.scaled(map_tileSize, map_tileSize, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    
    QGraphicsPixmapItem *item = addPixmap(scaled);
    item->setPos(col * map_tileSize, row * map_tileSize);
    item->setZValue(layer == LayerType::BACKGROUND ? BACKGROUND_Z : FOREGROUND_Z);
    item_at(row, col, layer) = item;
}

void MapScene::clear_tile(int row, int col, LayerType layer) {
    QGraphicsPixmapItem *&item = item_at(row, col, layer);
    delete item;
    item = nullptr;
}


void MapScene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    handle_mouse(event);
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    handle_mouse(event);
}

void MapScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event) {
    last_row = -1;
    last_col = -1;
    QGraphicsScene::mouseReleaseEvent(event);
}

void MapScene::handle_mouse(QGraphicsSceneMouseEvent *event) {
    int row, col;
    if (!cell_at(event->scenePos(), row, col)) {
        return;
    }

    if (event->buttons() & Qt::LeftButton) {
        last_row = row;
        last_col = col;
        emit cell_painted(row, col);
    } else if (event->buttons() & Qt::RightButton) {
        last_row = row;
        last_col = col;
        emit cell_erased(row, col);
    }
}

bool MapScene::cell_at(const QPointF &pos, int &row, int &col) const {
    if (pos.x() < 0 || pos.y() < 0) {
        return false;
    }
    col = int(pos.x()) / map_tileSize;
    row = int(pos.y()) / map_tileSize;
    return row < map_rows && col < map_cols;
}
