#include "characterscreen.h"

#include "ui_characterscreen.h"

CharacterScreen::CharacterScreen(QWidget* parent): QWidget(parent), ui(new Ui::CharacterScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &CharacterScreen::backRequested);
    connect(ui->playButton, &QPushButton::clicked, this, &CharacterScreen::playRequested);
}

CharacterScreen::~CharacterScreen() { delete ui; }
