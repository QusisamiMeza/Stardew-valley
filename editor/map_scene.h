#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <QGraphicsScene>

class MapScene : public QGraphicsScene
{
    Q_OBJECT

public:

    MapScene(uint8_t tileSize, uint8_t rows, uint8_t cols, QObject *parent = nullptr);

private:
    uint8_t map_tileSize;
    uint8_t map_rows;
    uint8_t map_cols;

    void create_grid_map();
};

#endif // MAP_SCENE_H
