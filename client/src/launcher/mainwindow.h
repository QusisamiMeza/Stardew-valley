#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <string>

#include "farmerportrait.h"
#include "launchermusic.h"
#include "launcherresult.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class LoginScreen;
class StartScreen;
class CreateGameScreen;
class CharacterScreen;
class LoadGameScreen;
class JoinGameScreen;
class ClientNetwork;

class MainWindow: public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(ClientNetwork& network, QWidget* parent = nullptr);
    // Lo que eligio el jugador al cerrar el launcher
    const LauncherResult& result() const { return launcherResult; }
    ~MainWindow();

private:
    ClientNetwork& network;
    Ui::MainWindow* ui;
    LoginScreen* loginScreen;
    StartScreen* startScreen;
    CreateGameScreen* createGameScreen;
    CharacterScreen* characterScreen;
    LoadGameScreen* loadGameScreen;
    JoinGameScreen* joinGameScreen;
    QWidget* characterOrigin = nullptr;
    LauncherResult launcherResult;
    const QMap<JoinStatus, QString> statusMessages;
    std::string username;
    FarmerPortrait portrait;
    LauncherMusic music;

    void refreshWorlds();
    void showScreen(QWidget* screen);
    void showCharacterScreen(QWidget* origin);
    void onJoinCodeSubmitted(const QString& code);
    void onCharacterConfigured(const QString& name, int hat, int hair, int shirt, int pants);
    void refreshSavedGames();
    void onGameSelected(const QString& gameName, const QString& characterName);
};
#endif  // MAINWINDOW_H
