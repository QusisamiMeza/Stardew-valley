#include "ui/map_scene.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsSceneMouseEvent>
#include <QPen>
#include <algorithm>
#include <cmath>
#include <map>

#include "ui/assets_set.h"

const qreal GRID_LINES_Z = 10;
const qreal EMPTY_MAP_Z = 0;
const qreal BACKGROUND_Z = 1;
const qreal WALL_Z = 2;
const qreal DECORATION_Z = 3;
const qreal FOREGROUND_Z = 4;
const qreal PORTAL_Z = 5;
const qreal AREA_PREVIEW_Z = 6;

const std::map<TileLayer, qreal> LAYER_Z = {
        {TileLayer::BACKGROUND, BACKGROUND_Z},
        {TileLayer::WALL, WALL_Z},
        {TileLayer::DECORATION, DECORATION_Z},
        {TileLayer::FOREGROUND, FOREGROUND_Z},
};

const QColor EMPTY_MAP_COLOR(210, 210, 210);
const QColor PORTAL_COLOR(150, 60, 200, 110);
const QColor ENEMY_SPAWN_COLOR(220, 40, 40, 110);
const QColor PLAYER_SPAWN_COLOR(40, 110, 230, 130);
const QColor FLAME_COLOR(255, 140, 0, 110);

MapScene::MapScene(uint8_t tile_size, uint16_t rows, uint16_t cols, QObject* parent,
                   bool with_grid):
        QGraphicsScene(parent),
        map_tile_size(tile_size),
        map_rows(rows),
        map_cols(cols),
        with_grid(with_grid),
        tiles{{TileLayer::BACKGROUND, CellItems(rows, cols)},
              {TileLayer::WALL, CellItems(rows, cols)},
              {TileLayer::DECORATION, CellItems(rows, cols)},
              {TileLayer::FOREGROUND, CellItems(rows, cols)}},
        portals(rows, cols),
        entities(rows, cols),
        enemy_spawns(rows, cols),
        player_spawns(rows, cols),
        flames(rows, cols) {
    setSceneRect(0, 0, cols * tile_size, rows * tile_size);
    if (with_grid) {
        setBackgroundBrush(QColor(40, 40, 40));
    }

    create_grid_map();
}

void MapScene::create_grid_map() {
    if (!with_grid) {
        return;
    }

    const int width = map_cols * map_tile_size;
    const int height = map_rows * map_tile_size;

    QGraphicsItem* empty_map = addRect(0, 0, width, height, Qt::NoPen, EMPTY_MAP_COLOR);
    empty_map->setZValue(EMPTY_MAP_Z);
    grid_items.push_back(empty_map);

    const QPen pen(QColor(0, 0, 0, 80), 0);
    for (int col = 0; col <= map_cols; ++col) {
        const int x = col * map_tile_size;
        QGraphicsItem* line = addLine(x, 0, x, height, pen);
        line->setZValue(GRID_LINES_Z);
        grid_items.push_back(line);
    }

    for (int row = 0; row <= map_rows; ++row) {
        const int y = row * map_tile_size;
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

    for (auto& [layer, cells]: tiles) {
        cells.resize(rows, cols);
    }

    portals.resize(rows, cols);
    entities.resize(rows, cols);
    enemy_spawns.resize(rows, cols);
    player_spawns.resize(rows, cols);
    flames.resize(rows, cols);

    map_rows = rows;
    map_cols = cols;

    clear_grid_map();
    create_grid_map();
    setSceneRect(0, 0, cols * map_tile_size, rows * map_tile_size);
}

void MapScene::place(CellItems& cells, int row, int col, QGraphicsItem* item, qreal z,
                     const QString& tooltip) {
    item->setZValue(z);
    item->setToolTip(tooltip);
    cells.set(row, col, item);
}

void MapScene::set_tile(int row, int col, TileLayer layer, const QPixmap& pixmap,
                        uint8_t footprint_w, uint8_t footprint_h) {
    place(tiles.at(layer), row, col, add_asset_item(row, col, pixmap, footprint_w, footprint_h),
          LAYER_Z.at(layer));
}

std::optional<GridCell> MapScene::object_anchor_at(int row, int col) const {
    const QRectF cell(col * map_tile_size, row * map_tile_size, map_tile_size, map_tile_size);

    for (const QGraphicsItem* item: items(cell, Qt::IntersectsItemShape, Qt::DescendingOrder)) {
        if (const std::optional<GridCell> anchor = tiles.at(TileLayer::FOREGROUND).cell_of(item)) {
            return anchor;
        }
    }

    return std::nullopt;
}

QGraphicsPixmapItem* MapScene::add_asset_item(int row, int col, const QPixmap& pixmap,
                                              uint8_t footprint_w, uint8_t footprint_h) {
    const qreal scale = qreal(map_tile_size) / SOURCE_TILE_SIZE;
    const QPixmap scaled =
            pixmap.scaled(pixmap.size() * scale, Qt::IgnoreAspectRatio, Qt::FastTransformation);

    const int base_y = (row + footprint_h) * map_tile_size;
    const int center_x = col * map_tile_size + footprint_w * map_tile_size / 2;

    QGraphicsPixmapItem* item = addPixmap(scaled);
    item->setPos(center_x - scaled.width() / 2, base_y - scaled.height());

    return item;
}

void MapScene::clear_tile(int row, int col, TileLayer layer) { tiles.at(layer).clear(row, col); }

void MapScene::clear_tiles() {
    for (auto& [layer, cells]: tiles) {
        cells.clear_all();
    }
}

void MapScene::set_portal(int row, int col, const QString& tooltip) {
    QGraphicsRectItem* item = addRect(col * map_tile_size, row * map_tile_size, map_tile_size,
                                      map_tile_size, QPen(PORTAL_COLOR.darker(), 0), PORTAL_COLOR);
    place(portals, row, col, item, PORTAL_Z, tooltip);
}

void MapScene::set_portal(int row, int col, const QPixmap& pixmap, const QString& tooltip) {
    place(portals, row, col, add_asset_item(row, col, pixmap, 1, 1), PORTAL_Z, tooltip);
}

void MapScene::clear_portal(int row, int col) { portals.clear(row, col); }

void MapScene::clear_portals() { portals.clear_all(); }

void MapScene::set_entity(int row, int col, const QPixmap& pixmap, const QString& tooltip) {
    place(entities, row, col, add_asset_item(row, col, pixmap, 1, 1), FOREGROUND_Z, tooltip);
}

void MapScene::clear_entity(int row, int col) { entities.clear(row, col); }

void MapScene::clear_entities() { entities.clear_all(); }

void MapScene::set_enemy_spawn(int row, int col) {
    QGraphicsRectItem* item =
            addRect(col * map_tile_size, row * map_tile_size, map_tile_size, map_tile_size,
                    QPen(ENEMY_SPAWN_COLOR.darker(), 0), ENEMY_SPAWN_COLOR);
    place(enemy_spawns, row, col, item, PORTAL_Z, "Spawn de enemigos");
}

void MapScene::clear_enemy_spawn(int row, int col) { enemy_spawns.clear(row, col); }

void MapScene::clear_enemy_spawns() { enemy_spawns.clear_all(); }

void MapScene::set_player_spawn(int row, int col) {
    QGraphicsRectItem* item =
            addRect(col * map_tile_size, row * map_tile_size, map_tile_size, map_tile_size,
                    QPen(PLAYER_SPAWN_COLOR.darker(), 0), PLAYER_SPAWN_COLOR);
    place(player_spawns, row, col, item, PORTAL_Z, "Spawn del jugador");
}

void MapScene::clear_player_spawn(int row, int col) { player_spawns.clear(row, col); }

void MapScene::clear_player_spawns() { player_spawns.clear_all(); }

void MapScene::set_flame(int row, int col, int flame_row, int flame_col) {
    QGraphicsRectItem* item =
            addRect(flame_col * map_tile_size, flame_row * map_tile_size, map_tile_size,
                    map_tile_size, QPen(FLAME_COLOR.darker(), 0), FLAME_COLOR);
    place(flames, row, col, item, PORTAL_Z);
}

void MapScene::clear_flame(int row, int col) { flames.clear(row, col); }

void MapScene::clear_flames() { flames.clear_all(); }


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

void MapScene::show_area_preview(int start_row, int start_col, int end_row, int end_col,
                                 const QColor& color) {
    if (!area_preview) {
        area_preview = addRect(QRectF());
        area_preview->setZValue(AREA_PREVIEW_Z);
    }

    area_preview->setPen(QPen(color.darker(), 0));
    area_preview->setBrush(color);

    const int min_row = std::min(start_row, end_row);
    const int min_col = std::min(start_col, end_col);
    const int rows = std::abs(end_row - start_row) + 1;
    const int cols = std::abs(end_col - start_col) + 1;
    area_preview->setRect(min_col * map_tile_size, min_row * map_tile_size, cols * map_tile_size,
                          rows * map_tile_size);
}

void MapScene::hide_area_preview() {
    delete area_preview;
    area_preview = nullptr;
}

bool MapScene::cell_at(const QPointF& pos, int& row, int& col) const {
    col = int(std::floor(pos.x() / map_tile_size));
    row = int(std::floor(pos.y() / map_tile_size));

    return row >= 0 && row < map_rows && col >= 0 && col < map_cols;
}
