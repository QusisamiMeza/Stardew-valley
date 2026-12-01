#include "connection.h"

#include <QApplication>

#include "../launcher/app_fonts.h"

#include "connectionwindow.h"

ConnectionResult runConnectionWindow(int argc, char* argv[]) {
    QApplication app(argc, argv);
    AppFonts::install(app);

    ConnectionWindow window;
    window.show();
    app.exec();

    return window.result();
}
