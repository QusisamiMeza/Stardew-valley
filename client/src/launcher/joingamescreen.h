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
    // Muestra un mensaje de error en la pantalla
    void showError(const QString& message);

Q_SIGNALS:
    void backRequested();
    void codeSubmitted(const QString& code);

private:
    void onNextClicked();
    Ui::JoinGameScreen* ui;
};

#endif  // JOINGAMESCREEN_H
