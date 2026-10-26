#include "loadgamescreen.h"

#include "ui_loadgamescreen.h"

LoadGameScreen::LoadGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::LoadGameScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &LoadGameScreen::backRequested);
    connect(ui->playButton, &QPushButton::clicked, this, &LoadGameScreen::playRequested);
}

LoadGameScreen::~LoadGameScreen() { delete ui; }
