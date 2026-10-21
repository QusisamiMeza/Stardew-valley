#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QMainWindow>

#include "map.h"

class QCloseEvent;
class QGraphicsView;
class MapScene;
class AssetsSet;

class MapEditor : public QMainWindow
{
    Q_OBJECT

public:
    explicit MapEditor(QWidget *parent = nullptr);

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    MapScene *map_scene;
    QGraphicsView *view;
    AssetsSet *assetsSet;

    Map map;

    void create_assets_set();
};

#endif // MAP_EDITOR_H
