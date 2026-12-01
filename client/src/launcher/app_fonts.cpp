#include "app_fonts.h"

#include <QFont>
#include <QFontDatabase>
#include <QString>

namespace {
constexpr int FONT_SIZE = 14;
}  // namespace

void AppFonts::install(QApplication& app) {
    const int regularId = QFontDatabase::addApplicationFont(":/fonts/PixelBookCL-Regular.ttf");
    const int lightId = QFontDatabase::addApplicationFont(":/fonts/PixelBookLigth-Regular.ttf");
    if (regularId != -1) {
        const QString regular = QFontDatabase::applicationFontFamilies(regularId).at(0);
        app.setFont(QFont(regular, FONT_SIZE));
    }
    if (lightId != -1) {
        const QString light = QFontDatabase::applicationFontFamilies(lightId).at(0);
        app.setFont(QFont(light, FONT_SIZE), "QLineEdit");
    }
}
