#ifndef CREATEGAMESCREEN_H
#define CREATEGAMESCREEN_H

#include <QWidget>

class QListWidgetItem;

namespace Ui {
class CreateGameScreen;
}

class CreateGameScreen: public QWidget {
    Q_OBJECT

public:
    explicit CreateGameScreen(QWidget* parent = nullptr);
    ~CreateGameScreen();
    // Agrega un mundo a la lista con su vista previa
    void addWorld(const QString& displayName, const QString& mapId, const QString& previewPath);
    // Muestra un mensaje de error en la pantalla
    void showError(const QString& message);
    // Vacia la lista de mundos
    void clearWorlds();

Q_SIGNALS:
    void backRequested();
    void gameConfigured(const QString& gameName, const QString& worldName);

private:
    QListWidgetItem* selectedWorld() const;
    void onWorldChanged();
    void onNextClicked();
    Ui::CreateGameScreen* ui;
};

#endif  // CREATEGAMESCREEN_H
