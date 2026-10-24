#include "ui/menu_window.h"
#include "ui_menu_window.h"
#include "ui/map_editor.h"

#include <QPixmap>
#include <QPalette>
#include <QBrush>
#include <QResizeEvent>
#include <QFileDialog>
#include <QMessageBox>

EditorMenu::EditorMenu(QWidget *parent): QDialog(parent), ui(new Ui::EditorMenu) {
    ui->setupUi(this);
    setWindowTitle("Menu Editor");

    const int windowWidth = 1200;
    const int windowHeight = 750;
    this->setFixedSize(windowWidth, windowHeight);

    QPixmap pix(":/img/img/SW-Map-Editor.png");
    if (!pix.isNull()) {
        int offsetY = 100;  
        int rectHeight = std::min(pix.height() - offsetY, windowHeight);
        QPixmap cropped = pix.copy(0, offsetY, pix.width(), rectHeight);
        QPalette pal;
        pal.setBrush(QPalette::Window, cropped.scaled(windowWidth, windowHeight,
                                                      Qt::IgnoreAspectRatio,
                                                      Qt::SmoothTransformation));
        this->setPalette(pal);
        this->setAutoFillBackground(true);
    }
}

EditorMenu::~EditorMenu() {
    delete ui;
}

void EditorMenu::on_btnSalir_clicked() {
    this->close();
}

void EditorMenu::on_btnCrearMapa_clicked() {
   start_map_editor();
}

void EditorMenu::start_map_editor() {
    windowEditor = std::make_unique<MapEditor>();
    
    windowEditor->show();
    windowEditor->raise();
    windowEditor->activateWindow();

    this->close();
}
