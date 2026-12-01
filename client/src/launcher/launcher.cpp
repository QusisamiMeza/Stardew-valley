#include "launcher.h"

#include <QApplication>
#include <QFontDatabase>

#include "mainwindow.h"

LauncherResult runLauncher(int argc, char* argv[], ClientNetwork& network) {

    QApplication app(argc, argv);

    int regularId = QFontDatabase::addApplicationFont(":/fonts/PixelBookCL-Regular.ttf");
    int lightId = QFontDatabase::addApplicationFont(":/fonts/PixelBookLigth-Regular.ttf");
    if (regularId != -1) {
        QString regular = QFontDatabase::applicationFontFamilies(regularId).at(0);
        app.setFont(QFont(regular, 14));
    }
    if (lightId != -1) {
        QString light = QFontDatabase::applicationFontFamilies(lightId).at(0);
        app.setFont(QFont(light, 14), "QLineEdit");
    }

    MainWindow window(network);
    window.show();
    app.exec();

    return window.result();
}
