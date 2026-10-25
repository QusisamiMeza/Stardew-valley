#ifndef CREATEGAMESCREEN_H
#define CREATEGAMESCREEN_H

#include <QWidget>

namespace Ui {
class createGameScreen;
}

class createGameScreen: public QWidget {
    Q_OBJECT

public:
    explicit createGameScreen(QWidget* parent = nullptr);
    ~createGameScreen();

private:
    Ui::createGameScreen* ui;
};

#endif  // CREATEGAMESCREEN_H
