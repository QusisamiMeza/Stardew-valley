#include "mainwindow.h"

#include "./ui_mainwindow.h"

#include "characterscreen.h"
#include "creategamescreen.h"
#include "joingamescreen.h"
#include "loadgamescreen.h"
#include "startscreen.h"

MainWindow::MainWindow(QWidget* parent): QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    startScreen = new StartScreen(this);
    createGameScreen = new CreateGameScreen(this);
    characterScreen = new CharacterScreen(this);
    loadGameScreen = new LoadGameScreen(this);
    joinGameScreen = new JoinGameScreen(this);

    ui->stackedWidget->addWidget(startScreen);
    ui->stackedWidget->addWidget(createGameScreen);
    ui->stackedWidget->addWidget(characterScreen);
    ui->stackedWidget->addWidget(loadGameScreen);
    ui->stackedWidget->addWidget(joinGameScreen);

    // PROVISORIO la lista real de mundos la va a mandar el servidor.
    createGameScreen->addWorld("default", ":/images/fondo_menu.jpg");
    createGameScreen->addWorld("Sky Farm", ":/images/fondo_cielo.png");
    createGameScreen->addWorld("No image", "");
    // PROVISORIO: la lista de partidas guardadas la va a mandar el servidor
    loadGameScreen->addSavedGame("My farm", "Vegetta777", ":/images/logo.png", false);
    loadGameScreen->addSavedGame("Coop farm", "Player2", "", true);

    showScreen(startScreen);

    // inicio
    connect(startScreen, &StartScreen::createRequested, this,
            [this]() { showScreen(createGameScreen); });
    connect(startScreen, &StartScreen::loadRequested, this,
            [this]() { showScreen(loadGameScreen); });
    connect(startScreen, &StartScreen::joinRequested, this,
            [this]() { showScreen(joinGameScreen); });
    connect(startScreen, &StartScreen::exitRequested, this, &MainWindow::close);

    // create screen
    connect(createGameScreen, &CreateGameScreen::backRequested, this,
            [this]() { showScreen(startScreen); });
    connect(createGameScreen, &CreateGameScreen::gameConfigured, this,
            [this](const QString& gameName, const QString& worldName) {
                launcherResult.gameName = gameName.toStdString();
                launcherResult.worldName = worldName.toStdString();
                showCharacterScreen(createGameScreen);
            });

    // join/coop screen
    connect(joinGameScreen, &JoinGameScreen::backRequested, this,
            [this]() { showScreen(startScreen); });
    connect(joinGameScreen, &JoinGameScreen::codeSubmitted, this, &MainWindow::onJoinCodeSubmitted);

    // character screen
    connect(characterScreen, &CharacterScreen::backRequested, this,
            [this]() { showScreen(characterOrigin); });
    connect(characterScreen, &CharacterScreen::characterConfigured, this,
            [this](const QString& name, int hat, int hair, int shirt, int pants) {
                launcherResult.characterName = name.toStdString();
                launcherResult.look = {hat, hair, shirt, pants};
                launcherResult.mode = (characterOrigin == createGameScreen) ? LauncherMode::Create :
                                                                              LauncherMode::Join;
                close();
            });

    // load screen
    connect(loadGameScreen, &LoadGameScreen::backRequested, this,
            [this]() { showScreen(startScreen); });
    // PROVISORIO: después esto pasa el control al juego (SDL).
    connect(loadGameScreen, &LoadGameScreen::gameSelected, this, [this](const QString& gameName) {
        launcherResult.gameName = gameName.toStdString();
        launcherResult.mode = LauncherMode::Load;
        close();
    });
}

void MainWindow::showScreen(QWidget* screen) { ui->stackedWidget->setCurrentWidget(screen); }

void MainWindow::showCharacterScreen(QWidget* origin) {
    characterOrigin = origin;
    showScreen(characterScreen);
}

void MainWindow::onJoinCodeSubmitted(const QString& code) {
    // PROVISORIO para poder pasar a la prox screen. Conectar con servidor cuando se pueda
    bool valid = (code == "1234");
    if (!valid) {
        joinGameScreen->showError("Invalid code");
        return;
    }
    launcherResult.joinCode = code.toStdString();
    showCharacterScreen(joinGameScreen);
}

MainWindow::~MainWindow() { delete ui; }
