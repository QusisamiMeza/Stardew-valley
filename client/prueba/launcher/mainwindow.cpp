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
    connect(createGameScreen, &CreateGameScreen::nextRequested, this,
            [this]() { showCharacterScreen(createGameScreen); });

    // join/coop screen
    connect(joinGameScreen, &JoinGameScreen::backRequested, this,
            [this]() { showScreen(startScreen); });
    connect(joinGameScreen, &JoinGameScreen::codeSubmitted, this, &MainWindow::onJoinCodeSubmitted);

    // character screen
    connect(characterScreen, &CharacterScreen::backRequested, this,
            [this]() { showScreen(characterOrigin); });
    connect(characterScreen, &CharacterScreen::playRequested, this, &MainWindow::close);

    // load screen
    connect(loadGameScreen, &LoadGameScreen::backRequested, this,
            [this]() { showScreen(startScreen); });
    connect(loadGameScreen, &LoadGameScreen::playRequested, this, &MainWindow::close);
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
    showCharacterScreen(joinGameScreen);
}

MainWindow::~MainWindow() { delete ui; }
