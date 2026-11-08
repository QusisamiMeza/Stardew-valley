#include <QApplication>

#include "ui/menu_window.h"

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);
    EditorMenu w;
    w.show();
    return a.exec();
}