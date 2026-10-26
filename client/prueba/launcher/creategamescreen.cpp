#include "creategamescreen.h"

#include "ui_creategamescreen.h"

CreateGameScreen::CreateGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::CreateGameScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &CreateGameScreen::backRequested);
    connect(ui->nextButton, &QPushButton::clicked, this, &CreateGameScreen::nextRequested);
}

CreateGameScreen::~CreateGameScreen() { delete ui; }
