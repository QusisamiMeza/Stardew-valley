#include "loginscreen.h"

#include "ui_loginscreen.h"

LoginScreen::LoginScreen(QWidget* parent): QWidget(parent), ui(new Ui::LoginScreen) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    connect(ui->exitButton, &QPushButton::clicked, this, &LoginScreen::exitRequested);
    connect(ui->loginButton, &QPushButton::clicked, this, &LoginScreen::onLoginClicked);
    connect(ui->usernameInput, &QLineEdit::returnPressed, this, &LoginScreen::onLoginClicked);
    connect(ui->usernameInput, &QLineEdit::textChanged, this,
            [this]() { ui->errorLabel->clear(); });
}

void LoginScreen::onLoginClicked() {
    const QString username = ui->usernameInput->text().trimmed();
    if (username.isEmpty()) {
        showError("Ingresá tu usuario");
        return;
    }
    // cppcheck-suppress shadowFunction
    Q_EMIT usernameSubmitted(username);
}

void LoginScreen::showError(const QString& message) { ui->errorLabel->setText(message); }

LoginScreen::~LoginScreen() { delete ui; }
