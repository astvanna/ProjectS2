#include "MainWindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    // Initialize the Qt Application
    QApplication a(argc, argv);

    // Apply high DPI scaling attributes for crisp visuals on 4K/Retina displays
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    // Instantiate and show the main window
    MainWindow w;
    w.show();

    // Enter the Qt application event loop
    return a.exec();
}