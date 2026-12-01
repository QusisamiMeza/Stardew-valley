#ifndef APP_FONTS_H
#define APP_FONTS_H

#include <QApplication>

class AppFonts {
public:
    // Carga las fuentes pixel y las deja por defecto en app
    static void install(QApplication& app);
};

#endif  // APP_FONTS_H
