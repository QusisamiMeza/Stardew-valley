#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "launcherresult.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class StartScreen;
class CreateGameScreen;
class CharacterScreen;
class LoadGameScreen;
class JoinGameScreen;

class MainWindow: public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    const LauncherResult& result() const { return launcherResult; }
    ~MainWindow();

private:
    Ui::MainWindow* ui;
    StartScreen* startScreen;
    CreateGameScreen* createGameScreen;
    CharacterScreen* characterScreen;
    LoadGameScreen* loadGameScreen;
    JoinGameScreen* joinGameScreen;
    QWidget* characterOrigin = nullptr;
    LauncherResult launcherResult;

    void showScreen(QWidget* screen);
    void showCharacterScreen(QWidget* origin);
    void onJoinCodeSubmitted(const QString& code);
};
#endif  // MAINWINDOW_H
