#include "startscreen.h"

#include "ui_startscreen.h"

StartScreen::StartScreen(QWidget* parent): QWidget(parent), ui(new Ui::StartScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    connect(ui->exitButton, &QPushButton::clicked, this, &StartScreen::exitRequested);
}

StartScreen::~StartScreen() { delete ui; }
