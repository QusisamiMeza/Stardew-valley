#include "loadgamescreen.h"

#include <QListWidgetItem>
#include <QPixmap>

#include "ui_loadgamescreen.h"

namespace {
constexpr int CharacterNameRole = Qt::UserRole;
constexpr int CharacterImageRole = Qt::UserRole + 1;
constexpr int MultiplayerRole = Qt::UserRole + 2;
}  // namespace

LoadGameScreen::LoadGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::LoadGameScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &LoadGameScreen::backRequested);
    connect(ui->playButton, &QPushButton::clicked, this, &LoadGameScreen::onPlayClicked);
    connect(ui->saveGameList, &QListWidget::itemSelectionChanged, this,
            &LoadGameScreen::onGameChanged);
}

LoadGameScreen::~LoadGameScreen() { delete ui; }

void LoadGameScreen::addSavedGame(const QString& gameName, const QString& characterName,
                                  const QPixmap& characterImage, bool multiplayer) {
    auto* item = new QListWidgetItem(gameName, ui->saveGameList);
    item->setData(CharacterNameRole, characterName);
    item->setData(CharacterImageRole, characterImage);
    item->setData(MultiplayerRole, multiplayer);
}

void LoadGameScreen::showError(const QString& message) { ui->errorLabel->setText(message); }

QListWidgetItem* LoadGameScreen::selectedGame() const {
    const QList<QListWidgetItem*> selected = ui->saveGameList->selectedItems();
    return selected.isEmpty() ? nullptr : selected.first();
}

void LoadGameScreen::onGameChanged() {
    ui->errorLabel->clear();

    QListWidgetItem* game = selectedGame();
    if (!game) {
        ui->typeGame->clear();
        ui->nameCharacterLabel->clear();
        ui->characterImage->clear();
        return;
    }

    ui->typeGame->setText(game->data(MultiplayerRole).toBool() ? "Multijugador" : "Un jugador");
    ui->nameCharacterLabel->setText(game->data(CharacterNameRole).toString());

    const QPixmap image = game->data(CharacterImageRole).value<QPixmap>();
    if (image.isNull()) {
        ui->characterImage->setText("Sin vista previa");
        return;
    }
    ui->characterImage->setPixmap(
            image.scaled(ui->characterImage->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
}

void LoadGameScreen::onPlayClicked() {
    QListWidgetItem* game = selectedGame();
    if (!game) {
        showError("Elegí una partida");
        return;
    }
    // cppcheck-suppress shadowFunction
    Q_EMIT gameSelected(game->text(), game->data(CharacterNameRole).toString());
}

void LoadGameScreen::clearSavedGames() { ui->saveGameList->clear(); }
