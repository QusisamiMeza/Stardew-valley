#include "joingamescreen.h"

#include "ui_joingamescreen.h"

JoinGameScreen::JoinGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::JoinGameScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &JoinGameScreen::backRequested);
    connect(ui->nextButton, &QPushButton::clicked, this, &JoinGameScreen::nextRequested);
}

JoinGameScreen::~JoinGameScreen() { delete ui; }
