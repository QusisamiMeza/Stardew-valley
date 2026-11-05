#ifndef CHARACTERSCREEN_H
#define CHARACTERSCREEN_H

#include <QPixmap>
#include <QWidget>

namespace Ui {
class CharacterScreen;
}

class CharacterScreen: public QWidget {
    Q_OBJECT

public:
    explicit CharacterScreen(QWidget* parent = nullptr);
    ~CharacterScreen();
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
    QPixmap baseSheet;
    QPixmap hatSheet;
    QPixmap hairSheet;
    QPixmap shirtSheet;
    QPixmap pantsSheet;
};

#endif  // CHARACTERSCREEN_H
