#include "mainwindow.h"

#include "../network/client_network.h"
#include "./ui_mainwindow.h"

#include "characterscreen.h"
#include "creategamescreen.h"
#include "joingamescreen.h"
#include "loadgamescreen.h"
#include "loginscreen.h"
#include "startscreen.h"

MainWindow::MainWindow(ClientNetwork& network, QWidget* parent):
        QMainWindow(parent),
        network(network),
        ui(new Ui::MainWindow),
        statusMessages({
                {JoinStatus::GAME_NOT_FOUND, "Partida no encontrada"},
                {JoinStatus::GAME_FULL, "La partida está llena"},
                {JoinStatus::INVALID_NAME, "Nombre inválido"},
                {JoinStatus::NOT_AUTHORIZED, "No tenés acceso a esta partida"},
                {JoinStatus::GAME_ALREADY_EXISTS, "La partida ya existe"},
                {JoinStatus::PLAYER_NAME_TAKEN, "Ese nombre de personaje ya está en uso"},
                {JoinStatus::USER_ALREADY_CONNECTED, "El usuario ya está conectado"},
        }),
        music(QString(ASSETS_PATH) + "/audio/music/menu.mp3") {
    ui->setupUi(this);
    loginScreen = new LoginScreen(this);
    startScreen = new StartScreen(this);
    createGameScreen = new CreateGameScreen(this);
    characterScreen = new CharacterScreen(this);
    loadGameScreen = new LoadGameScreen(this);
    joinGameScreen = new JoinGameScreen(this);

    ui->stackedWidget->addWidget(loginScreen);
    ui->stackedWidget->addWidget(startScreen);
    ui->stackedWidget->addWidget(createGameScreen);
    ui->stackedWidget->addWidget(characterScreen);
    ui->stackedWidget->addWidget(loadGameScreen);
    ui->stackedWidget->addWidget(joinGameScreen);

    showScreen(loginScreen);

    // login
    connect(loginScreen, &LoginScreen::usernameSubmitted, this, [this](const QString& name) {
        username = name.toStdString();
        showScreen(startScreen);
    });
    connect(loginScreen, &LoginScreen::exitRequested, this, &MainWindow::close);

    // inicio
    connect(startScreen, &StartScreen::createRequested, this, [this]() {
        refreshWorlds();
        showScreen(createGameScreen);
    });
    connect(startScreen, &StartScreen::loadRequested, this, [this]() {
        refreshSavedGames();
        showScreen(loadGameScreen);
    });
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

    connect(loadGameScreen, &LoadGameScreen::gameSelected, this, &MainWindow::onGameSelected);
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
            response = network.create_game(CreateGame{.username = username,
                                                      .player_name = name.toStdString(),
                                                      .appearance = appearance,
                                                      .game_name = launcherResult.gameName,
                                                      .map_name = launcherResult.worldName});
        } else {
            response = network.join_game(JoinGame{.username = username,
                                                  .player_name = name.toStdString(),
                                                  .appearance = appearance,
                                                  .game_code = launcherResult.joinCode});
        }
        if (response.status != JoinStatus::SUCCESS) {
            characterScreen->showError(statusMessages.value(response.status, "Error desconocido"));
            return;
        }
        launcherResult.characterName = name.toStdString();
        launcherResult.look = appearance;
        launcherResult.joinResponse = response;
        launcherResult.mode = isCreate ? LauncherMode::Create : LauncherMode::Join;
        close();
    } catch (const std::exception&) {
        characterScreen->showError("Se perdió la conexión con el servidor");
    }
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::refreshWorlds() {
    createGameScreen->clearWorlds();
    try {
        const WorldList list = network.list_worlds();
        for (const WorldInfo& world: list.worlds) {
            const QString mapId = QString::fromStdString(world.map_id);
            const QString previewPath =
                    QString(MAPS_PATH) + "/" + mapId + "_utils/" + mapId + "_farm.png";
            createGameScreen->addWorld(QString::fromStdString(world.display_name), mapId,
                                       previewPath);
        }
    } catch (const std::exception&) {
        createGameScreen->showError("Se perdió la conexión con el servidor");
    }
}

void MainWindow::refreshSavedGames() {
    loadGameScreen->clearSavedGames();
    try {
        const GameList list = network.list_games(username);
        for (const GameInfo& game: list.games) {
            loadGameScreen->addSavedGame(QString::fromStdString(game.game_name),
                                         QString::fromStdString(game.player_name),
                                         portrait.render(game.player_appearance), game.multiplayer);
        }
    } catch (const std::exception&) {
        loadGameScreen->showError("Se perdió la conexión con el servidor");
    }
}

void MainWindow::onGameSelected(const QString& gameName, const QString& characterName) {
    try {
        const JoinResponse response =
                network.join_game(JoinGame{.username = username,
                                           .player_name = characterName.toStdString(),
                                           .game_code = gameName.toStdString()});
        if (response.status != JoinStatus::SUCCESS) {
            loadGameScreen->showError(statusMessages.value(response.status, "Error desconocido"));
            return;
        }
        launcherResult.gameName = gameName.toStdString();
        launcherResult.characterName = characterName.toStdString();
        launcherResult.joinResponse = response;
        launcherResult.mode = LauncherMode::Load;
        close();
    } catch (const std::exception&) {
        loadGameScreen->showError("Se perdió la conexión con el servidor");
    }
}
