#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <cstdint>
#include <vector>

#include <QGraphicsScene>

#include "assets_info.h"

class QGraphicsPixmapItem;

class MapScene : public QGraphicsScene
{
    Q_OBJECT

public:
    MapScene(uint8_t tileSize, uint8_t rows, uint8_t cols, QObject *parent = nullptr);

    void set_tile(int row, int col, LayerType layer, const QPixmap &pixmap);
    void clear_tile(int row, int col, LayerType layer);

signals:
    void cell_painted(int row, int col);
    void cell_erased(int row, int col);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
    uint8_t map_tileSize;
    uint8_t map_rows;
    uint8_t map_cols;
    int last_row = -1;
    int last_col = -1;

    std::vector<QGraphicsPixmapItem *> ground_items;
    std::vector<QGraphicsPixmapItem *> object_items;

    void create_grid_map();
    QGraphicsPixmapItem *&item_at(int row, int col, LayerType layer);
    void handle_mouse(QGraphicsSceneMouseEvent *event);
    bool cell_at(const QPointF &pos, int &row, int &col) const;
};

#endif // MAP_SCENE_H
