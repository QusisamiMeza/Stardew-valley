#include "launcher.h"

#include <QApplication>

#include "app_fonts.h"
#include "mainwindow.h"

LauncherResult runLauncher(int argc, char* argv[], ClientNetwork& network) {
    QApplication app(argc, argv);
    AppFonts::install(app);

    MainWindow window(network);
    window.show();
    app.exec();

    return window.result();
}
