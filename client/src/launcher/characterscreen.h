#ifndef CHARACTERSCREEN_H
#define CHARACTERSCREEN_H

#include <QWidget>

#include "farmerportrait.h"

namespace Ui {
class CharacterScreen;
}

class CharacterScreen: public QWidget {
    Q_OBJECT

public:
    explicit CharacterScreen(QWidget* parent = nullptr);
    ~CharacterScreen();
    // Muestra un mensaje de error en la pantalla
    void showError(const QString& message);

Q_SIGNALS:
    void backRequested();
    void characterConfigured(const QString& name, int hat, int hair, int shirt, int pants);

private:
    Ui::CharacterScreen* ui;
    void cycle(int& index, int step, int count);
    void updatePreview();
    void onPlayClicked();
    int hatIndex = 0;
    int hairIndex = 0;
    int shirtIndex = 0;
    int pantsIndex = 0;

    FarmerPortrait portrait;
};

#endif  // CHARACTERSCREEN_H
