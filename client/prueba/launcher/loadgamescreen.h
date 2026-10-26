#ifndef LOADGAMESCREEN_H
#define LOADGAMESCREEN_H

#include <QWidget>

namespace Ui {
class LoadGameScreen;
}

class LoadGameScreen: public QWidget {
    Q_OBJECT

public:
    explicit LoadGameScreen(QWidget* parent = nullptr);
    ~LoadGameScreen();

signals:
    void backRequested();
    void playRequested();

private:
    Ui::LoadGameScreen* ui;
};

#endif  // LOADGAMESCREEN_H
