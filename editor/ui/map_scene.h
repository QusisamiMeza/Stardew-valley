#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <QGraphicsScene>
#include <cstdint>
#include <vector>

#include "model/assets_info.h"

class QGraphicsItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;

class MapScene: public QGraphicsScene {
    Q_OBJECT

public:
    // Sin grilla (with_grid = false) no se dibujan las líneas, el fondo blanco ni el fondo gris:
    // sirve para exportar el mapa como imagen
    MapScene(uint8_t tileSize, uint16_t rows, uint16_t cols, QObject* parent = nullptr,
             bool with_grid = true);

    // (row, col) es el ancla: la esquina superior izquierda de la huella del objeto
    void set_tile(int row, int col, TileLayer layer, const QPixmap& pixmap, uint8_t footprint_w = 1,
                  uint8_t footprint_h = 1);
    void clear_tile(int row, int col, TileLayer layer);
    void clear_tiles();

    void set_portal(int row, int col, const QString& tooltip);
    void set_portal(int row, int col, const QPixmap& pixmap, const QString& tooltip);
    void clear_portal(int row, int col);
    void clear_portals();

    void set_entity(int row, int col, const QPixmap& pixmap, const QString& tooltip);
    void clear_entity(int row, int col);
    void clear_entities();

    void resize(uint16_t rows, uint16_t cols);

    void show_area_preview(int row1, int col1, int row2, int col2, const QColor& color);
    void hide_area_preview();

signals:
    void cell_pressed(int row, int col, Qt::MouseButton button);
    void cell_moved(int row, int col, Qt::MouseButtons buttons);
    void mouse_released(Qt::MouseButton button);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;

private:
    uint8_t map_tileSize;
    uint16_t map_rows;
    uint16_t map_cols;
    bool with_grid;

    QGraphicsRectItem* area_preview = nullptr;

    // TODO? Template Class??
    std::vector<QGraphicsPixmapItem*> ground_items;
    std::vector<QGraphicsPixmapItem*> object_items;
    std::vector<QGraphicsItem*> portal_items;
    std::vector<QGraphicsPixmapItem*> entity_items;
    std::vector<QGraphicsItem*> grid_items;

    void create_grid_map();
    void clear_grid_map();
    QGraphicsPixmapItem*& item_at(int row, int col, TileLayer layer);
    QGraphicsPixmapItem* add_asset_item(int row, int col, const QPixmap& pixmap,
                                        uint8_t footprint_w, uint8_t footprint_h);
    bool cell_at(const QPointF& pos, int& row, int& col) const;
};

#endif  // MAP_SCENE_H
