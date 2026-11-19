#include "connection.h"

#include <QApplication>
#include <QFontDatabase>

#include "connectionwindow.h"

ConnectionResult runConnectionWindow(int argc, char* argv[]) {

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

    ConnectionWindow window;
    window.show();
    app.exec();

    return window.result();
}
