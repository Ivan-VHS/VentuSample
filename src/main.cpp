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
    color: #FFFFFF;
    background-color: #080808;
    font-family: "Segoe UI", sans-serif;
    font-size: 10pt;
}
QMainWindow, QDialog { background-color: #080808; }
QLabel#brandSubtitle {
    color: #FFD700;
    font-size: 11pt;
    font-weight: 700;
    padding: 5px 2px 12px;
}
QPushButton {
    min-height: 30px;
    padding: 7px 13px;
    color: #E7ECEE;
    background: #181818;
    border: 1px solid #3A3A3A;
    border-radius: 8px;
    font-weight: 600;
}
QPushButton:hover { background: #242424; border-color: #FFD700; }
QPushButton:pressed { background: #111A1E; padding-top: 8px; }
QPushButton:disabled { color: #718087; background: #151D20; border-color: #28353A; }
QPushButton#primaryButton {
    color: #16130C;
    background: #FFD700;
    border-color: #D6B400;
    font-weight: 750;
}
QPushButton#primaryButton:hover { background: #FFF1A3; border-color: #FFF1A3; }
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
    background: #101010;
    border: 1px solid #3A3A3A;
    border-radius: 7px;
    selection-background-color: #2B2200;
    selection-color: #FFFFFF;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
QPlainTextEdit:focus, QTextEdit:focus { border: 1px solid #FFD700; }
QComboBox::drop-down { width: 25px; border: 0; }
QTreeWidget, QTableWidget, QListWidget {
    color: #E8EEF0;
    background: #101010;
    alternate-background-color: #181818;
    border: 1px solid #3A3A3A;
    border-radius: 9px;
    selection-background-color: #2B2200;
    selection-color: #FFFFFF;
    outline: 0;
}
QHeaderView::section {
    color: #FFD700;
    background: #1A1A1A;
    border: 0;
    border-bottom: 1px solid #43545A;
    padding: 9px 10px;
    font-weight: 700;
}
QTreeWidget::item { min-height: 27px; padding: 4px 3px; }
QGroupBox {
    margin-top: 12px;
    padding: 12px 9px 8px;
    color: #FFD700;
    border: 1px solid #3A3A3A;
    border-radius: 9px;
}
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
QSlider::groove:horizontal { height: 5px; background: #383838; border-radius: 3px; }
QSlider::sub-page:horizontal { background: #FFD700; border-radius: 3px; }
QSlider::handle:horizontal {
    width: 14px; margin: -5px 0; border-radius: 7px;
    background: #FFD700; border: 1px solid #D6B400;
}
QScrollBar:vertical { width: 10px; background: #101010; margin: 2px; }
QScrollBar::handle:vertical { min-height: 28px; background: #404040; border-radius: 5px; }
QScrollBar::handle:vertical:hover { background: #707070; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QToolTip { color: #F1EEE4; background: #202B2F; border: 1px solid #756B4C; padding: 5px; }

QTabWidget::pane { border:1px solid #3A3A3A; border-radius:10px; top:-1px; }
QTabBar::tab { min-height:38px; padding:8px 14px; margin-right:4px; color:#B8B8B8; background:#141414; border:1px solid #3A3A3A; border-bottom:0; border-top-left-radius:8px; border-top-right-radius:8px; }
QTabBar::tab:selected { color:#080808; background:#FFD700; border-color:#FFD700; font-weight:700; }
QMenuBar,QMenu,QToolBar { color:#FFFFFF; background:#111111; border:1px solid #3A3A3A; }
QMenuBar::item { padding:7px 10px; border-radius:6px; }
QMenuBar::item:selected,QMenu::item:selected { color:#080808; background:#FFD700; }
QMenu::item { min-height:30px; padding:7px 26px; }
QStatusBar { color:#B8B8B8; background:#101010; border-top:1px solid #3A3A3A; }
QToolButton { min-height:34px; min-width:34px; color:#FFFFFF; background:#181818; border:1px solid #3A3A3A; border-radius:8px; padding:5px; }
QToolButton:hover { border-color:#FFD700; background:#242424; }
QToolButton:checked { color:#080808; background:#FFD700; }
QCheckBox,QRadioButton { min-height:34px; spacing:9px; }
QCheckBox::indicator,QRadioButton::indicator { width:17px; height:17px; }
QCheckBox::indicator:checked,QRadioButton::indicator:checked { background:#FFD700; border:1px solid #FFD700; }
QSplitter::handle { background:#303030; }
QTableWidget::item:selected,QTreeWidget::item:selected,QListWidget::item:selected { color:#080808; background:#FFD700; }
QProgressBar { color:#FFFFFF; background:#202020; border:1px solid #454545; border-radius:6px; text-align:center; min-height:12px; }
QProgressBar::chunk { background:#FFD700; border-radius:5px; }
QDialogButtonBox QPushButton { min-width:100px; min-height:40px; }
QToolTip { color:#FFFFFF; background:#202020; border:1px solid #FFD700; padding:6px 8px; }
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
