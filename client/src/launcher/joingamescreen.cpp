#include "joingamescreen.h"

#include "ui_joingamescreen.h"

JoinGameScreen::JoinGameScreen(QWidget* parent): QWidget(parent), ui(new Ui::JoinGameScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->backButton, &QPushButton::clicked, this, &JoinGameScreen::backRequested);
    connect(ui->nextButton, &QPushButton::clicked, this, &JoinGameScreen::onNextClicked);
    connect(ui->codeInput, &QLineEdit::textChanged, this, [this]() { ui->errorLabel->clear(); });
}

JoinGameScreen::~JoinGameScreen() { delete ui; }

void JoinGameScreen::onNextClicked() {
    QString code = ui->codeInput->text();
    if (code.isEmpty()) {
        showError("Ingresá el código");
        return;
    }
    // cppcheck-suppress shadowFunction
    Q_EMIT codeSubmitted(code);
}

void JoinGameScreen::showError(const QString& message) { ui->errorLabel->setText(message); }
