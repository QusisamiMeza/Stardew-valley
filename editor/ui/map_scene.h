#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <cstdint>
#include <optional>
#include <vector>

#include <QGraphicsScene>

#include "model/assets_info.h"
#include "tools/paint_tool.h"

class QGraphicsItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;

class MapScene : public QGraphicsScene
{
    Q_OBJECT

public:
    MapScene(uint8_t tileSize, uint8_t rows, uint8_t cols, QObject *parent = nullptr);

    void set_tile(int row, int col, LayerType layer, const QPixmap &pixmap);
    void clear_tile(int row, int col, LayerType layer);
    void clear_tiles();

    void resize(uint8_t rows, uint8_t cols);

    void set_tool(PaintTool *tool);

    void show_area_preview(int row1, int col1, int row2, int col2, const QColor &color);
    void hide_area_preview();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

private:
    uint8_t map_tileSize;
    uint8_t map_rows;
    uint8_t map_cols;

    PaintTool *tool = nullptr;
    QGraphicsRectItem *area_preview = nullptr;

    std::vector<QGraphicsPixmapItem *> ground_items;
    std::vector<QGraphicsPixmapItem *> object_items;
    std::vector<QGraphicsItem *> grid_items;

    void create_grid_map();
    void clear_grid_map();
    QGraphicsPixmapItem *&item_at(int row, int col, LayerType layer);
    std::optional<MapCell> cell_at(const QPointF &pos) const;
};

#endif // MAP_SCENE_H
