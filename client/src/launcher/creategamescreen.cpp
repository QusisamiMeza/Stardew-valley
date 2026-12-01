#include "creategamescreen.h"

#include <QPixmap>

#include "ui_creategamescreen.h"

CreateGameScreen::CreateGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::CreateGameScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &CreateGameScreen::backRequested);
    connect(ui->nextButton, &QPushButton::clicked, this, &CreateGameScreen::onNextClicked);
    connect(ui->worldList, &QListWidget::itemSelectionChanged, this,
            &CreateGameScreen::onWorldChanged);
    connect(ui->gameNameInput, &QLineEdit::textChanged, this,
            [this]() { ui->errorLabel->clear(); });
}

CreateGameScreen::~CreateGameScreen() { delete ui; }

void CreateGameScreen::addWorld(const QString& displayName, const QString& mapId,
                                const QString& previewPath) {
    auto* item = new QListWidgetItem(displayName, ui->worldList);
    item->setData(Qt::UserRole, previewPath);
    item->setData(Qt::UserRole + 1, mapId);
}

void CreateGameScreen::clearWorlds() { ui->worldList->clear(); }

void CreateGameScreen::showError(const QString& message) { ui->errorLabel->setText(message); }

QListWidgetItem* CreateGameScreen::selectedWorld() const {
    QList<QListWidgetItem*> selected = ui->worldList->selectedItems();
    return selected.isEmpty() ? nullptr : selected.first();
}

void CreateGameScreen::onWorldChanged() {
    ui->errorLabel->clear();
    QListWidgetItem* world = selectedWorld();
    if (!world) {
        ui->previewImage->clear();
        return;
    }
    QPixmap preview(world->data(Qt::UserRole).toString());
    if (preview.isNull()) {
        ui->previewImage->setText("Sin vista previa");
        return;
    }
    ui->previewImage->setPixmap(
            preview.scaled(ui->previewImage->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
}

void CreateGameScreen::onNextClicked() {
    QString gameName = ui->gameNameInput->text().trimmed();
    if (gameName.isEmpty()) {
        showError("Ingresá un nombre para la partida");
        return;
    }
    if (gameName.contains('/') || gameName.contains('\\') || gameName.contains("..")) {
        showError("El nombre no puede contener '/', '\\' ni '..'");
        return;
    }
    QListWidgetItem* world = selectedWorld();
    if (!world) {
        showError("Elegí un mundo");
        return;
    }

    // cppcheck-suppress shadowFunction
    Q_EMIT gameConfigured(gameName, world->data(Qt::UserRole + 1).toString());
}
