#include "ui/editor_dialogs.h"

#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QStringList>

#include "ui/zone_names.h"
const QString MAPS_DIR = QString(ASSETS_DIR) + "/maps";
const QString MAP_FILE_FILTER = "Mapas (*.toml)";

EditorDialogs::EditorDialogs(QWidget& parent): parent(parent) {}

void EditorDialogs::show_message(const QString& title, const QString& text) const {
    QMessageBox::information(&parent, title, text);
}

void EditorDialogs::show_warning(const QString& title, const QString& text) const {
    QMessageBox::warning(&parent, title, text);
}

void EditorDialogs::show_error(const QString& title, const QString& text) const {
    QMessageBox::critical(&parent, title, text);
}

bool EditorDialogs::confirm_cancel_portal() const {
    const QMessageBox::StandardButton response = QMessageBox::question(
            &parent, "Creación de Portal en curso", "¿Desea cancelar la creación del portal?",
            QMessageBox::Yes | QMessageBox::No);

    return response == QMessageBox::Yes;
}

// TODO: borrar esto y usar un QMessageBox con detalles, como en el validador de mapas
bool EditorDialogs::confirm_invalid_save(const std::vector<std::string>& errors) const {
    QStringList details;
    for (const std::string& error: errors) {
        details << QString::fromStdString(error);
    }

    QMessageBox box(QMessageBox::Warning, "Mapa inválido",
                    QString("El mapa tiene %1 errores y el juego no lo va a poder cargar.\n"
                            "Si se guarda en la carpeta de mapas del servidor, este no arranca.\n\n"
                            "¿Guardar igual?")
                            .arg(errors.size()),
                    QMessageBox::Yes | QMessageBox::No, &parent);
    box.setDetailedText(details.join("\n"));
    box.setDefaultButton(QMessageBox::No);
    
    return box.exec() == QMessageBox::Yes;
}

std::optional<uint16_t> EditorDialogs::choose_zone(const std::vector<const Zone*>& zones) const {
    QStringList names;
    for (const Zone* zone: zones) {
        names << zone_name(*zone);
    }

    bool confirm = false;
    const QString chosen = QInputDialog::getItem(
            &parent, "Zona destino", "Selecciona la zona de destino", names, 0, false, &confirm);
    if (!confirm) {
        return std::nullopt;
    }

    return zones[names.indexOf(chosen)]->id();
}

QString EditorDialogs::ask_save_path() const {
    QString path = QFileDialog::getSaveFileName(&parent, "Guardar mapa", MAPS_DIR, MAP_FILE_FILTER);
    if (!path.isEmpty() && !path.endsWith(".toml")) {
        path += ".toml";
    }
    return path;
}
