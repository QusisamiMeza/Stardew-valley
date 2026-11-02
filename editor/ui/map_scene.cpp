#include "ui/map_scene.h"
#include "ui/assets_set.h"

#include <algorithm>
#include <cmath>

#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsSceneMouseEvent>
#include <QPen>

static constexpr qreal GRID_LINES_Z = 10;
static constexpr qreal EMPTY_MAP_Z = 0;
static constexpr qreal BACKGROUND_Z = 1;
static constexpr qreal FOREGROUND_Z = 2;
static constexpr qreal AREA_PREVIEW_Z = 3;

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

    QGraphicsItem *empty_map = addRect(0, 0, width, height, Qt::NoPen, Qt::white);
    empty_map->setZValue(EMPTY_MAP_Z);
    grid_items.push_back(empty_map);

    const QPen pen(QColor(0, 0, 0, 80), 0);
    for (int col = 0; col <= map_cols; ++col) {
        const int x = col * map_tileSize;
        QGraphicsItem *line = addLine(x, 0, x, height, pen);
        line->setZValue(GRID_LINES_Z);
        grid_items.push_back(line);
    }
    for (int row = 0; row <= map_rows; ++row) {
        const int y = row * map_tileSize;
        QGraphicsItem *line = addLine(0, y, width, y, pen);
        line->setZValue(GRID_LINES_Z);
        grid_items.push_back(line);
    }
}

void MapScene::clear_grid_map() {
    for (QGraphicsItem *item : grid_items) {
        delete item;
    }
    grid_items.clear();
}

void MapScene::resize(uint8_t rows, uint8_t cols) {
    hide_area_preview();

    std::vector<QGraphicsPixmapItem *> new_ground(rows * cols, nullptr);
    std::vector<QGraphicsPixmapItem *> new_object(rows * cols, nullptr);
    
    for (int row = 0; row < map_rows; ++row) {
        for (int col = 0; col < map_cols; ++col) {
            QGraphicsPixmapItem *ground = item_at(row, col, LayerType::BACKGROUND);
            QGraphicsPixmapItem *object = item_at(row, col, LayerType::FOREGROUND);
            if (row < rows && col < cols) {
                new_ground[row * cols + col] = ground;
                new_object[row * cols + col] = object;
            } else {
                delete ground;
                delete object;
            }
        }
    }
    
    ground_items = std::move(new_ground);
    object_items = std::move(new_object);

    map_rows = rows;
    map_cols = cols;

    clear_grid_map();
    create_grid_map();
    setSceneRect(0, 0, cols * map_tileSize, rows * map_tileSize);
}

QGraphicsPixmapItem *&MapScene::item_at(int row, int col, LayerType layer) {
    auto &items = (layer == LayerType::BACKGROUND) ? ground_items : object_items;
    return items[row * map_cols + col];
}

void MapScene::set_tile(int row, int col, LayerType layer, const QPixmap &pixmap) {
    clear_tile(row, col, layer);

    const qreal scale = qreal(map_tileSize) / SOURCE_TILE_SIZE;
    const QPixmap scaled = pixmap.scaled(pixmap.size() * scale, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    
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

void MapScene::clear_tiles() {
    for (auto *items : {&ground_items, &object_items}) {
        for (QGraphicsPixmapItem *&item : *items) {
            delete item;
            item = nullptr;
        }
    }
}


void MapScene::set_tool(PaintTool *new_tool) {
    tool = new_tool;
}

void MapScene::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    const std::optional<MapCell> cell = cell_at(event->scenePos());
    if (tool && cell) {
        tool->press(*cell, event->button());
    }
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent *event) {
    const std::optional<MapCell> cell = cell_at(event->scenePos());
    if (tool && cell) {
        tool->move(*cell, event->buttons());
    }
}

void MapScene::mouseReleaseEvent(QGraphicsSceneMouseEvent *event) {
    if (tool) {
        tool->release(event->button());
    }
    QGraphicsScene::mouseReleaseEvent(event);
}

void MapScene::show_area_preview(int row1, int col1, int row2, int col2, const QColor &color) {
    if (!area_preview) {
        area_preview = addRect(QRectF());
        area_preview->setZValue(AREA_PREVIEW_Z);
    }
    area_preview->setPen(QPen(color.darker(), 0));
    area_preview->setBrush(color);

    const int min_row = std::min(row1, row2);
    const int min_col = std::min(col1, col2);
    const int rows = std::abs(row2 - row1) + 1;
    const int cols = std::abs(col2 - col1) + 1;
    area_preview->setRect(min_col * map_tileSize, min_row * map_tileSize,
                          cols * map_tileSize, rows * map_tileSize);
}

void MapScene::hide_area_preview() {
    delete area_preview;
    area_preview = nullptr;
}

std::optional<MapCell> MapScene::cell_at(const QPointF &pos) const {
    const int col = int(std::floor(pos.x() / map_tileSize));
    const int row = int(std::floor(pos.y() / map_tileSize));
    if (row < 0 || row >= map_rows || col < 0 || col >= map_cols) {
        return std::nullopt;
    }
    
    return MapCell{row, col};
}
