#include "connectionwindow.h"

#include <QIntValidator>

#include "ui_connectionwindow.h"

const int MIN_PORT = 1024;
const int MAX_PORT = 65535;

ConnectionWindow::ConnectionWindow(QWidget* parent): QWidget(parent), ui(new Ui::ConnectionWindow) {
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    ui->portInput->setValidator(new QIntValidator(MIN_PORT, MAX_PORT, this));

    connect(ui->exitButton, &QPushButton::clicked, this, &ConnectionWindow::close);
    connect(ui->connectButton, &QPushButton::clicked, this, &ConnectionWindow::onConnectClicked);
    connect(ui->hostInput, &QLineEdit::returnPressed, this, &ConnectionWindow::onConnectClicked);
    connect(ui->portInput, &QLineEdit::returnPressed, this, &ConnectionWindow::onConnectClicked);
    connect(ui->hostInput, &QLineEdit::textChanged, this, [this]() { ui->errorLabel->clear(); });
    connect(ui->portInput, &QLineEdit::textChanged, this, [this]() { ui->errorLabel->clear(); });
}

void ConnectionWindow::onConnectClicked() {
    const QString host = ui->hostInput->text().trimmed();
    const QString port = ui->portInput->text().trimmed();
    if (host.isEmpty()) {
        showError("Ingresá el host");
        return;
    }
    if (port.isEmpty()) {
        showError("Ingresá el puerto");
        return;
    }

    connectionResult.confirmed = true;
    connectionResult.host = host.toStdString();
    connectionResult.port = port.toStdString();
    close();
}

void ConnectionWindow::showError(const QString& message) { ui->errorLabel->setText(message); }

ConnectionWindow::~ConnectionWindow() { delete ui; }
