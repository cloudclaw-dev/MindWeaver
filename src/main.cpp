#include "app/MainWindow.h"
#include "utils/Logger.h"

#include <QApplication>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char* argv[])
{
#ifdef Q_OS_WIN
    // Fix Chinese garbled output on Windows console — must be set before any logging
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    QApplication app(argc, argv);

    QApplication::setApplicationName("MindWeaver");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("MindWeaver");

    Logger::init();

    MainWindow window;
    window.resize(1200, 800);
    window.show();

    return app.exec();
}
