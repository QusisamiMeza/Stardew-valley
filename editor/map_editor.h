#ifndef MAP_EDITOR_H
#define MAP_EDITOR_H

#include <QMainWindow>

class QCloseEvent;
class QGraphicsView;
class MapScene;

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
    MapScene *scene;
    QGraphicsView *view;
};

#endif // MAP_EDITOR_H
