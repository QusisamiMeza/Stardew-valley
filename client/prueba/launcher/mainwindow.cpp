#include "mainwindow.h"

#include "./ui_mainwindow.h"

#include "startscreen.h"

MainWindow::MainWindow(QWidget* parent): QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    startScreen = new StartScreen(this);
    ui->stackedWidget->addWidget(startScreen);
    ui->stackedWidget->setCurrentWidget(startScreen);
    connect(startScreen, &StartScreen::exitRequested, this, &MainWindow::close);
}

MainWindow::~MainWindow() { delete ui; }
