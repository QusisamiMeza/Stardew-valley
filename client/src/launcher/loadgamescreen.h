#ifndef LOADGAMESCREEN_H
#define LOADGAMESCREEN_H

#include <QWidget>

class QListWidgetItem;
class QPixmap;

namespace Ui {
class LoadGameScreen;
}

class LoadGameScreen: public QWidget {
    Q_OBJECT

public:
    explicit LoadGameScreen(QWidget* parent = nullptr);
    ~LoadGameScreen();
    void addSavedGame(const QString& gameName, const QString& characterName,
                      const QPixmap& characterImage, bool multiplayer);
    void showError(const QString& message);
    void clearSavedGames();

Q_SIGNALS:
    void backRequested();
    void gameSelected(const QString& gameName, const QString& characterName);

private:
    Ui::LoadGameScreen* ui;
    QListWidgetItem* selectedGame() const;
    void onGameChanged();
    void onPlayClicked();
};

#endif  // LOADGAMESCREEN_H
