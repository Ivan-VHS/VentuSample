#include "mainwindow.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <cstdio>
#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Request Per-Monitor V2 scaling before Qt creates the first native window.
    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
#endif
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Ivan-VHS");
    QCoreApplication::setApplicationName("VentuSample");
    QCoreApplication::setApplicationVersion("0.2.0");
    QApplication::setFont(QFont("Segoe UI", 10));
    app.setStyleSheet(QStringLiteral(R"QSS(
QWidget {
    color: #E9EEF0;
    background-color: #101619;
    font-family: "Segoe UI", sans-serif;
    font-size: 10pt;
}
QMainWindow, QDialog { background-color: #0B1114; }
QLabel#brandSubtitle {
    color: #E8C776;
    font-size: 11pt;
    font-weight: 700;
    padding: 5px 2px 12px;
}
QPushButton {
    min-height: 30px;
    padding: 7px 13px;
    color: #E7ECEE;
    background: #1A252A;
    border: 1px solid #35464D;
    border-radius: 8px;
    font-weight: 600;
}
QPushButton:hover { background: #243238; border-color: #9D895A; }
QPushButton:pressed { background: #111A1E; padding-top: 8px; }
QPushButton:disabled { color: #718087; background: #151D20; border-color: #28353A; }
QPushButton#primaryButton {
    color: #16130C;
    background: #E8C56F;
    border-color: #D7B45E;
    font-weight: 750;
}
QPushButton#primaryButton:hover { background: #F1D58B; border-color: #F1D58B; }
QPushButton#dangerButton {
    color: #FFF0ED;
    background: #713B39;
    border-color: #A35C54;
}
QPushButton#dangerButton:hover { background: #854642; border-color: #C17B70; }
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QPlainTextEdit, QTextEdit {
    min-height: 30px;
    padding: 5px 9px;
    color: #EDF1F2;
    background: #0D1417;
    border: 1px solid #35464D;
    border-radius: 7px;
    selection-background-color: #665A39;
    selection-color: #FFFFFF;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
QPlainTextEdit:focus, QTextEdit:focus { border: 1px solid #E8C56F; }
QComboBox::drop-down { width: 25px; border: 0; }
QTreeWidget, QTableWidget, QListWidget {
    color: #E8EEF0;
    background: #0D1417;
    alternate-background-color: #141E22;
    border: 1px solid #35464D;
    border-radius: 9px;
    selection-background-color: #3C3A2D;
    selection-color: #FFF4D5;
    outline: 0;
}
QHeaderView::section {
    color: #D9C58F;
    background: #182328;
    border: 0;
    border-bottom: 1px solid #43545A;
    padding: 9px 10px;
    font-weight: 700;
}
QTreeWidget::item { min-height: 27px; padding: 4px 3px; }
QGroupBox {
    margin-top: 12px;
    padding: 12px 9px 8px;
    color: #D9C58F;
    border: 1px solid #35464D;
    border-radius: 9px;
}
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
QSlider::groove:horizontal { height: 5px; background: #34444A; border-radius: 3px; }
QSlider::sub-page:horizontal { background: #D2B66D; border-radius: 3px; }
QSlider::handle:horizontal {
    width: 14px; margin: -5px 0; border-radius: 7px;
    background: #F0D28A; border: 1px solid #B69A5B;
}
QScrollBar:vertical { width: 10px; background: #0D1417; margin: 2px; }
QScrollBar::handle:vertical { min-height: 28px; background: #405158; border-radius: 5px; }
QScrollBar::handle:vertical:hover { background: #71847F; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QToolTip { color: #F1EEE4; background: #202B2F; border: 1px solid #756B4C; padding: 5px; }
)QSS"));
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
