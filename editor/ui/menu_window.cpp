#include "ui/menu_window.h"

#include <QBrush>
#include <QFileDialog>
#include <QPalette>
#include <QPixmap>
#include <algorithm>

#include "ui/map_editor_window.h"

#include "ui_menu_window.h"

EditorMenu::EditorMenu(QWidget* parent): QDialog(parent), ui(new Ui::EditorMenu) {
    ui->setupUi(this);
    setWindowTitle("Menu Editor");

    const int windowWidth = 1200;
    const int windowHeight = 750;
    this->setMinimumSize(windowWidth, windowHeight);

    QPixmap pix(":/img/img/SW-Map-Editor.png");
    if (!pix.isNull()) {
        int offsetY = 100;
        int rectHeight = std::min(pix.height() - offsetY, windowHeight);
        background = pix.copy(0, offsetY, pix.width(), rectHeight);
        this->setAutoFillBackground(true);
    }

    apply_background();
}

EditorMenu::~EditorMenu() { delete ui; }

void EditorMenu::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);
    ui->centralwidget->setGeometry(rect());
    apply_background();
}

void EditorMenu::apply_background() {
    if (background.isNull()) {
        return;
    }

    QPalette pal;
    pal.setBrush(QPalette::Window,
                 background.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    this->setPalette(pal);
}

void EditorMenu::on_btnSalir_clicked() { this->close(); }

void EditorMenu::on_btnCrearMapa_clicked() { start_map_editor(""); }

void EditorMenu::on_btnEditarMapa_clicked() {
    QString map_path = QFileDialog::getOpenFileName(
            this, "Seleccionar Mapa para Editar", QString(ASSETS_DIR) + "/maps",
            "Archivos de Mapa (*.toml);;Todos los archivos (*.*)");

    if (map_path.isEmpty()) {
        return;
    }

    start_map_editor(map_path);
}

void EditorMenu::start_map_editor(const QString& map_path) {
    windowEditor = std::make_unique<MapEditorWindow>(map_path);

    windowEditor->show();
    windowEditor->raise();
    windowEditor->activateWindow();

    this->close();
}
