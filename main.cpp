// main.cpp
#include <QApplication>
#include "src/view/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    window.setWindowTitle("OBD-II DTC Reader");
    window.resize(800, 600);
    window.show();

    return app.exec();
}
