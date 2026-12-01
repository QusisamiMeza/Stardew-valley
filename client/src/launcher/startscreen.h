#ifndef STARTSCREEN_H
#define STARTSCREEN_H

#include <QWidget>

namespace Ui {
class StartScreen;
}

class StartScreen: public QWidget {
    Q_OBJECT

public:
    explicit StartScreen(QWidget* parent = nullptr);
    ~StartScreen();

Q_SIGNALS:
    void exitRequested();
    void createRequested();
    void loadRequested();
    void joinRequested();

private:
    Ui::StartScreen* ui;
};

#endif  // STARTSCREEN_H
