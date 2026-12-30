#include "mainwindow.hpp"
#include "ui_ux.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <cstdio>
#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Ivan-VHS");
    QCoreApplication::setApplicationName("VentuSample");
    QCoreApplication::setApplicationVersion("0.2.0");
    QApplication::setFont(QFont("Segoe UI", 10));
    if (app.arguments().contains(QStringLiteral("--self-test"))) {
        // Construct the real window and all UI/domain adapters, but do not
        // show it or start the event loop. CI uses this to catch packaging
        // and Qt runtime failures without requiring an audio device.
        MainWindow window;
        QString error;
        if (!window.runPersistenceSelfTest(error)) {
            std::fprintf(stderr, "VentuSample persistence self-test failed: %s\\n",
                         error.toUtf8().constData());
            return 1;
        }
        return 0;
    }
    if (app.arguments().contains(QStringLiteral("--version"))) {
        std::puts("VentuSample 0.2.0");
        return 0;
    }
    MainWindow window;
    window.show();
    return app.exec();
}
