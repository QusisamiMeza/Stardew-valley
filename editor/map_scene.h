#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <QGraphicsScene>

class MapScene : public QGraphicsScene
{
    Q_OBJECT

public:
    static constexpr int ROWS = 24;
    static constexpr int COLS = 24;
    static constexpr int TILE_SIZE = 32;

    explicit MapScene(QObject *parent = nullptr);

private:
    void create_grid_map();
};

#endif // MAP_SCENE_H
