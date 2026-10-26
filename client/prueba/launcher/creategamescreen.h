#ifndef CREATEGAMESCREEN_H
#define CREATEGAMESCREEN_H

#include <QWidget>

namespace Ui {
class CreateGameScreen;
}

class CreateGameScreen: public QWidget {
    Q_OBJECT

public:
    explicit CreateGameScreen(QWidget* parent = nullptr);
    ~CreateGameScreen();

signals:
    void backRequested();
    void nextRequested();

private:
    Ui::CreateGameScreen* ui;
};

#endif  // CREATEGAMESCREEN_H
