#ifndef LOGINSCREEN_H
#define LOGINSCREEN_H

#include <QWidget>

namespace Ui {
class LoginScreen;
}

class LoginScreen: public QWidget {
    Q_OBJECT

public:
    explicit LoginScreen(QWidget* parent = nullptr);

    // Muestra un mensaje de error en la pantalla
    void showError(const QString& message);

    ~LoginScreen();

Q_SIGNALS:
    void exitRequested();
    void usernameSubmitted(const QString& username);

private:
    void onLoginClicked();
    Ui::LoginScreen* ui;
};

#endif  // LOGINSCREEN_H
