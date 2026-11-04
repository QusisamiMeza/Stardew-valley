#include "mainwindow.h"

#include "../network/client_network.h"
#include "./ui_mainwindow.h"

#include "characterscreen.h"
#include "creategamescreen.h"
#include "joingamescreen.h"
#include "loadgamescreen.h"
#include "startscreen.h"

MainWindow::MainWindow(ClientNetwork& network, QWidget* parent):
        QMainWindow(parent),
        network(network),
        ui(new Ui::MainWindow),
        statusMessages({
                {JoinStatus::GAME_NOT_FOUND, "Game not found"},
                {JoinStatus::GAME_FULL, "Game is full"},
                {JoinStatus::INVALID_NAME, "Invalid name"},
        }) {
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

    // PROVISORIO: la lista de partidas guardadas la va a mandar el servidor
    loadGameScreen->addSavedGame("My farm", "Vegetta777", ":/images/logo.png", false);
    loadGameScreen->addSavedGame("Coop farm", "Player2", "", true);

    showScreen(startScreen);

    // inicio
    connect(startScreen, &StartScreen::createRequested, this, [this]() {
        refreshWorlds();
        showScreen(createGameScreen);
    });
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
            &MainWindow::onCharacterConfigured);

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
    launcherResult.joinCode = code.toStdString();
    showCharacterScreen(joinGameScreen);
}

void MainWindow::onCharacterConfigured(const QString& name, int hat, int hair, int shirt,
                                       int pants) {
    const bool isCreate = (characterOrigin == createGameScreen);
    const PlayerAppearance appearance{static_cast<uint8_t>(hat), static_cast<uint8_t>(hair),
                                      static_cast<uint8_t>(shirt), static_cast<uint8_t>(pants)};
    try {
        JoinResponse response;
        if (isCreate) {
            response = network.create_game(CreateGame{.player_name = name.toStdString(),
                                                      .appearance = appearance,
                                                      .game_name = launcherResult.gameName,
                                                      .map_name = launcherResult.worldName});
        } else {
            response = network.join_game(JoinGame{.player_name = name.toStdString(),
                                                  .appearance = appearance,
                                                  .game_code = launcherResult.joinCode});
        }
        if (response.status != JoinStatus::SUCCESS) {
            characterScreen->showError(statusMessages.value(response.status, "Unknown error"));
            return;
        }
        launcherResult.characterName = name.toStdString();
        launcherResult.look = appearance;
        launcherResult.joinResponse = response;
        launcherResult.mode = isCreate ? LauncherMode::Create : LauncherMode::Join;
        close();
    } catch (const std::exception&) {
        characterScreen->showError("Connection to the server lost");
    }
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::refreshWorlds() {
    createGameScreen->clearWorlds();
    try {
        const WorldList list = network.list_worlds();
        for (const WorldInfo& world: list.worlds) {
            createGameScreen->addWorld(QString::fromStdString(world.display_name),
                                       QString::fromStdString(world.map_id), "");
        }
    } catch (const std::exception&) {
        createGameScreen->showError("Connection to the server lost");
    }
}
