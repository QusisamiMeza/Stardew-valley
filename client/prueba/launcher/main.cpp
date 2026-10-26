#include <QApplication>
#include <QFontDatabase>

#include "mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);

    int regularId = QFontDatabase::addApplicationFont(":/fonts/PixelBookCL-Regular.ttf");
    int lightId = QFontDatabase::addApplicationFont(":/fonts/PixelBookLigth-Regular.ttf");
    if (regularId != -1) {
        QString regular = QFontDatabase::applicationFontFamilies(regularId).at(0);
        a.setFont(QFont(regular, 14));
    }
    if (lightId != -1) {
        QString light = QFontDatabase::applicationFontFamilies(lightId).at(0);
        a.setFont(QFont(light, 14), "QLineEdit");
    }

    MainWindow w;
    w.show();
    return a.exec();
}
