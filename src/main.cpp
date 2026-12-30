#include "mainwindow.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <QFontDatabase>
#include <QStringList>
#include <cstdio>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Ivan-VHS");
    QCoreApplication::setApplicationName("VentuSample");
    QCoreApplication::setApplicationVersion("0.2.0");
    QFont applicationFont = QApplication::font();
    const QStringList installedFonts = QFontDatabase().families();
    const QStringList preferredFonts{
        QStringLiteral("Inter"),
        QStringLiteral("SF Pro Text"),
        QStringLiteral("Segoe UI Variable"),
        QStringLiteral("Segoe UI"),
        QStringLiteral("Noto Sans"),
        QStringLiteral("Ubuntu"),
        QStringLiteral("DejaVu Sans")
    };
    for (const QString& family : preferredFonts) {
        if (installedFonts.contains(family, Qt::CaseInsensitive)) {
            applicationFont.setFamily(family);
            break;
        }
    }
    applicationFont.setPointSizeF(10.0);
    QApplication::setFont(applicationFont);
    if (app.arguments().contains(QStringLiteral("--self-test"))) {
        // Construct the real window and all UI/domain adapters, but do not
        // show it or start the event loop. CI uses this to catch packaging
        // and Qt runtime failures without requiring an audio device.
        MainWindow window;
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
