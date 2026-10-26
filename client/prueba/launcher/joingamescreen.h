#ifndef JOINGAMESCREEN_H
#define JOINGAMESCREEN_H

#include <QWidget>

namespace Ui {
class JoinGameScreen;
}

class JoinGameScreen: public QWidget {
    Q_OBJECT

public:
    explicit JoinGameScreen(QWidget* parent = nullptr);
    ~JoinGameScreen();

signals:
    void backRequested();
    void nextRequested();

private:
    Ui::JoinGameScreen* ui;
};

#endif  // JOINGAMESCREEN_H
