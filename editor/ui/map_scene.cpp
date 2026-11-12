#include "ui/map_scene.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsSceneMouseEvent>
#include <QPen>
#include <algorithm>
#include <cmath>

#include "ui/assets_set.h"

const qreal GRID_LINES_Z = 10;
const qreal EMPTY_MAP_Z = 0;
const qreal BACKGROUND_Z = 1;
const qreal FOREGROUND_Z = 2;
const qreal PORTAL_Z = 3;
const qreal AREA_PREVIEW_Z = 5;

const QColor EMPTY_MAP_COLOR(210, 210, 210);
const QColor PORTAL_COLOR(150, 60, 200, 110);

MapScene::MapScene(uint8_t tileSize, uint16_t rows, uint16_t cols, QObject* parent, bool with_grid):
        QGraphicsScene(parent),
        map_tileSize(tileSize),
        map_rows(rows),
        map_cols(cols),
        with_grid(with_grid),
        ground_items(std::size_t(rows) * cols, nullptr),
        object_items(std::size_t(rows) * cols, nullptr),
        portal_items(std::size_t(rows) * cols, nullptr),
        entity_items(std::size_t(rows) * cols, nullptr) {
    setSceneRect(0, 0, cols * tileSize, rows * tileSize);
    if (with_grid) {
        setBackgroundBrush(QColor(40, 40, 40));
    }
    create_grid_map();
}

void MapScene::create_grid_map() {
    if (!with_grid) {
        return;
    }

    const int width = map_cols * map_tileSize;
    const int height = map_rows * map_tileSize;

    QGraphicsItem* empty_map = addRect(0, 0, width, height, Qt::NoPen, EMPTY_MAP_COLOR);
    empty_map->setZValue(EMPTY_MAP_Z);
    grid_items.push_back(empty_map);

    const QPen pen(QColor(0, 0, 0, 80), 0);
    for (int col = 0; col <= map_cols; ++col) {
        const int x = col * map_tileSize;
        QGraphicsItem* line = addLine(x, 0, x, height, pen);
        line->setZValue(GRID_LINES_Z);
        grid_items.push_back(line);
    }
    
    for (int row = 0; row <= map_rows; ++row) {
        const int y = row * map_tileSize;
        QGraphicsItem* line = addLine(0, y, width, y, pen);
        line->setZValue(GRID_LINES_Z);
        grid_items.push_back(line);
    }
}

void MapScene::clear_grid_map() {
    for (QGraphicsItem* item: grid_items) {
        delete item;
    }
    grid_items.clear();
}

void MapScene::resize(uint16_t rows, uint16_t cols) {
    hide_area_preview();

    std::vector<QGraphicsPixmapItem*> new_ground(std::size_t(rows) * cols, nullptr);
    std::vector<QGraphicsPixmapItem*> new_object(std::size_t(rows) * cols, nullptr);
    std::vector<QGraphicsItem*> new_portal(std::size_t(rows) * cols, nullptr);
    std::vector<QGraphicsPixmapItem*> new_entity(std::size_t(rows) * cols, nullptr);

    for (int row = 0; row < map_rows; ++row) {
        for (int col = 0; col < map_cols; ++col) {
            QGraphicsPixmapItem* ground = item_at(row, col, TileLayer::BACKGROUND);
            QGraphicsPixmapItem* object = item_at(row, col, TileLayer::FOREGROUND);
            QGraphicsItem* portal = portal_items[row * map_cols + col];
            QGraphicsPixmapItem* entity = entity_items[row * map_cols + col];
            if (row < rows && col < cols) {
                new_ground[row * cols + col] = ground;
                new_object[row * cols + col] = object;
                new_portal[row * cols + col] = portal;
                new_entity[row * cols + col] = entity;
            } else {
                delete ground;
                delete object;
                delete portal;
                delete entity;
            }
        }
    }

    ground_items = std::move(new_ground);
    object_items = std::move(new_object);
    portal_items = std::move(new_portal);
    entity_items = std::move(new_entity);

    map_rows = rows;
    map_cols = cols;

    clear_grid_map();
    create_grid_map();
    setSceneRect(0, 0, cols * map_tileSize, rows * map_tileSize);
}

QGraphicsPixmapItem*& MapScene::item_at(int row, int col, TileLayer layer) {
    auto& items = (layer == TileLayer::BACKGROUND) ? ground_items : object_items;
    return items[row * map_cols + col];
}

void MapScene::set_tile(int row, int col, TileLayer layer, const QPixmap& pixmap,
                        uint8_t footprint_w, uint8_t footprint_h) {
    clear_tile(row, col, layer);

    QGraphicsPixmapItem* item = add_asset_item(row, col, pixmap, footprint_w, footprint_h);
    item->setZValue(layer == TileLayer::BACKGROUND ? BACKGROUND_Z : FOREGROUND_Z);
    item_at(row, col, layer) = item;
}

QGraphicsPixmapItem* MapScene::add_asset_item(int row, int col, const QPixmap& pixmap,
                                              uint8_t footprint_w, uint8_t footprint_h) {
    const qreal scale = qreal(map_tileSize) / SOURCE_TILE_SIZE;
    const QPixmap scaled =
            pixmap.scaled(pixmap.size() * scale, Qt::IgnoreAspectRatio, Qt::FastTransformation);

    const int base_y = (row + footprint_h) * map_tileSize;
    const int center_x = col * map_tileSize + footprint_w * map_tileSize / 2;

    QGraphicsPixmapItem* item = addPixmap(scaled);
    item->setPos(center_x - scaled.width() / 2, base_y - scaled.height());

    return item;
}

void MapScene::clear_tile(int row, int col, TileLayer layer) {
    QGraphicsPixmapItem*& item = item_at(row, col, layer);
    delete item;
    item = nullptr;
}

void MapScene::clear_tiles() {
    for (auto* items: {&ground_items, &object_items}) {
        for (QGraphicsPixmapItem*& item: *items) {
            delete item;
            item = nullptr;
        }
    }
}

void MapScene::set_portal(int row, int col, const QString& tooltip) {
    clear_portal(row, col);

    QGraphicsRectItem* item = addRect(col * map_tileSize, row * map_tileSize, map_tileSize,
                                      map_tileSize, QPen(PORTAL_COLOR.darker(), 0), PORTAL_COLOR);
    item->setZValue(PORTAL_Z);
    item->setToolTip(tooltip);
    portal_items[row * map_cols + col] = item;
}

void MapScene::set_portal(int row, int col, const QPixmap& pixmap, const QString& tooltip) {
    clear_portal(row, col);

    QGraphicsPixmapItem* item = add_asset_item(row, col, pixmap, 1, 1);
    item->setZValue(PORTAL_Z);
    item->setToolTip(tooltip);
    portal_items[row * map_cols + col] = item;
}

void MapScene::clear_portal(int row, int col) {
    QGraphicsItem*& item = portal_items[row * map_cols + col];
    delete item;
    item = nullptr;
}

void MapScene::clear_portals() {
    for (QGraphicsItem*& item: portal_items) {
        delete item;
        item = nullptr;
    }
}

void MapScene::set_entity(int row, int col, const QPixmap& pixmap, const QString& tooltip) {
    clear_entity(row, col);

    QGraphicsPixmapItem* item = add_asset_item(row, col, pixmap, 1, 1);
    item->setZValue(FOREGROUND_Z);
    item->setToolTip(tooltip);
    entity_items[row * map_cols + col] = item;
}

void MapScene::clear_entity(int row, int col) {
    QGraphicsPixmapItem*& item = entity_items[row * map_cols + col];
    delete item;
    item = nullptr;
}

void MapScene::clear_entities() {
    for (QGraphicsPixmapItem*& item: entity_items) {
        delete item;
        item = nullptr;
    }
}


void MapScene::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    int row, col;
    if (cell_at(event->scenePos(), row, col)) {
        emit cell_pressed(row, col, event->button());
    }
}

void MapScene::mouseMoveEvent(QGraphicsSceneMouseEvent* event) {
    int row, col;
    if (cell_at(event->scenePos(), row, col)) {
        emit cell_moved(row, col, event->buttons());
    }
}

void MapScene::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {
    emit mouse_released(event->button());
    QGraphicsScene::mouseReleaseEvent(event);
}

void MapScene::show_area_preview(int row1, int col1, int row2, int col2, const QColor& color) {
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
    area_preview->setRect(min_col * map_tileSize, min_row * map_tileSize, cols * map_tileSize,
                          rows * map_tileSize);
}

void MapScene::hide_area_preview() {
    delete area_preview;
    area_preview = nullptr;
}

bool MapScene::cell_at(const QPointF& pos, int& row, int& col) const {
    col = int(std::floor(pos.x() / map_tileSize));
    row = int(std::floor(pos.y() / map_tileSize));

    return row >= 0 && row < map_rows && col >= 0 && col < map_cols;
}
