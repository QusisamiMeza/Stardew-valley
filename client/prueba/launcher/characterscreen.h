#ifndef CHARACTERSCREEN_H
#define CHARACTERSCREEN_H

#include <QWidget>

namespace Ui {
class CharacterScreen;
}

class CharacterScreen: public QWidget {
    Q_OBJECT

public:
    explicit CharacterScreen(QWidget* parent = nullptr);
    ~CharacterScreen();

signals:
    void backRequested();
    void playRequested();

private:
    Ui::CharacterScreen* ui;
};

#endif  // CHARACTERSCREEN_H
