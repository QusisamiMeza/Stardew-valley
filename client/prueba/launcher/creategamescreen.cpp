#include "creategamescreen.h"

#include "ui_creategamescreen.h"

createGameScreen::createGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::createGameScreen) {
    ui->setupUi(this);
}

createGameScreen::~createGameScreen() { delete ui; }
