#ifndef CONNECTIONWINDOW_H
#define CONNECTIONWINDOW_H

#include <QWidget>

#include "connectionresult.h"

namespace Ui {
class ConnectionWindow;
}

class ConnectionWindow: public QWidget {
    Q_OBJECT

public:
    explicit ConnectionWindow(QWidget* parent = nullptr);

    // Host y puerto que ingreso el jugador
    const ConnectionResult& result() const { return connectionResult; }

    ~ConnectionWindow();

private:
    void onConnectClicked();
    void showError(const QString& message);

    Ui::ConnectionWindow* ui;
    ConnectionResult connectionResult;
};

#endif  // CONNECTIONWINDOW_H
