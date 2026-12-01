#ifndef EDITORMENU_H
#define EDITORMENU_H

#include <QDialog>
#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui {
class EditorMenu;
}
QT_END_NAMESPACE

class MapEditorWindow;

class EditorMenu: public QDialog {
    Q_OBJECT

public:
    EditorMenu(QWidget* parent = nullptr);

    ~EditorMenu();

private slots:
    void on_btnSalir_clicked();
    void on_btnCrearMapa_clicked();
    void on_btnEditarMapa_clicked();

private:
    Ui::EditorMenu* ui;
    std::unique_ptr<MapEditorWindow> windowEditor;

    void start_map_editor(const QString& map_path);
};
#endif  // EDITORMENU_H
