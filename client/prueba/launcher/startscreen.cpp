#include "startscreen.h"

#include "ui_startscreen.h"

StartScreen::StartScreen(QWidget* parent): QWidget(parent), ui(new Ui::StartScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    connect(ui->exitButton, &QPushButton::clicked, this, &StartScreen::exitRequested);
    connect(ui->createButton, &QPushButton::clicked, this, &StartScreen::createRequested);
    connect(ui->loadButton, &QPushButton::clicked, this, &StartScreen::loadRequested);
    connect(ui->coopButton, &QPushButton::clicked, this, &StartScreen::joinRequested);
}

StartScreen::~StartScreen() { delete ui; }
