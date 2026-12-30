#include "mainwindow.hpp"
#include <QPalette>
#include "audio_script_dialog.hpp"
#include "quantum_audio_lab.hpp"
#include "ui_ux.hpp"
#include "mora_theme.hpp"
#include "ventu_concept_theme.hpp"
#include "midi_export.hpp"
#include "arrangement_project.hpp"
#include "cineforge_dialog.hpp"
#include "creative_pack_dialog.hpp"
#include "audio_suite_dialog.hpp"
#include "audio_workstation_dialog.hpp"
#ifdef VENTU_HAS_DAW_STUDIO
#include "daw_studio_widget.hpp"
#endif

#include <QApplication>
#include <QBoxLayout>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDialog>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFontDatabase>
#include <QFileDialog>
#include <QFrame>
#include <QFileInfo>
#include <QGridLayout>
#include <QGraphicsDropShadowEffect>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QMessageBox>
#include <QMenuBar>
#include <QDialogButtonBox>
#include <QTimer>
#include <QFontDatabase>
#include <QInputDialog>
#include <QKeySequence>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QProcess>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QTabBar>
#include <QListWidgetItem>
#include <QSizePolicy>
#include <QLinearGradient>
#include <QStackedWidget>
#include <QPolygonF>
#include <QStatusBar>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QUuid>
#include <QPushButton>
#include <QScrollArea>
#include <QScreen>
#include <QSplitter>
#include <QShortcut>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QUrl>
#include <QWidget>
#include <QDir>
#include <QMetaObject>
#include <QMenu>
#include <QMenuBar>
#include <QTimer>
#include <QUndoCommand>
#include <QUndoStack>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <system_error>


namespace {

class StudioTimelinePreview final : public QWidget {
public:
    explicit StudioTimelinePreview(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("studioTimelinePreview"));
        setMinimumHeight(205);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAccessibleName(QStringLiteral("Arrangement and multitrack design preview"));
        setAccessibleDescription(QStringLiteral(
            "Visual arrangement guide. Import audio and open Ventu DAW for editable clips and live waveforms."));
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF area = QRectF(rect()).adjusted(1, 1, -1, -1);
        painter.fillRect(area, QColor("#0E1822"));

        constexpr qreal labelWidth = 118.0;
        constexpr qreal rulerHeight = 32.0;
        const qreal gridWidth = std::max<qreal>(1.0, area.width() - labelWidth - 10.0);
        const std::array<QColor, 4> colors{
            QColor("#67D9E5"), QColor("#9C8FE8"), QColor("#E9BD86"), QColor("#69CBBE")
        };
        const std::array<QString, 4> names{
            QStringLiteral("DRUMS_01"), QStringLiteral("BASS_02"),
            QStringLiteral("SAMPLE_CHOP"), QStringLiteral("STRINGS_PAD")
        };
        const qreal laneHeight = std::max<qreal>(26.0, (area.height() - rulerHeight) / 4.0);

        painter.fillRect(QRectF(area.left(), area.top(), area.width(), rulerHeight),
                         QColor("#14232F"));
        painter.setPen(QPen(QColor("#304553"), 1.0));
        painter.drawLine(QPointF(area.left(), area.top() + rulerHeight),
                         QPointF(area.right(), area.top() + rulerHeight));
        painter.setPen(QColor("#8FA5B4"));
        painter.drawText(QRectF(area.left() + 12, area.top(), labelWidth - 18, rulerHeight),
                         Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("TRACK / BAR"));

        for (int bar = 0; bar <= 8; ++bar) {
            const qreal x = area.left() + labelWidth + gridWidth * bar / 8.0;
            painter.setPen(QPen(QColor("#304553"), 1.0,
                                bar % 2 == 0 ? Qt::SolidLine : Qt::DotLine));
            painter.drawLine(QPointF(x, area.top() + rulerHeight),
                             QPointF(x, area.bottom()));
            if (bar < 8) {
                painter.setPen(QColor("#8297A7"));
                painter.drawText(QRectF(x + 5, area.top() + 4, 30, 22),
                                 Qt::AlignLeft | Qt::AlignVCenter,
                                 QStringLiteral("%1").arg(bar * 2 + 1, 2, 10, QLatin1Char('0')));
            }
        }

        for (int lane = 0; lane < 4; ++lane) {
            const qreal top = area.top() + rulerHeight + lane * laneHeight;
            const QRectF laneRect(area.left(), top, area.width(), laneHeight);
            painter.fillRect(laneRect, lane % 2 == 0
                ? QColor("#101E29") : QColor("#12212D"));
            painter.setPen(QPen(QColor("#263B49"), 0.8));
            painter.drawLine(QPointF(area.left(), laneRect.bottom()),
                             QPointF(area.right(), laneRect.bottom()));
            painter.setPen(colors[static_cast<std::size_t>(lane)]);
            painter.drawText(QRectF(area.left() + 12, top, labelWidth - 18, laneHeight),
                             Qt::AlignVCenter | Qt::AlignLeft, names[static_cast<std::size_t>(lane)]);

            const qreal clipX = area.left() + labelWidth
                + gridWidth * (lane == 0 ? 0.02 : lane == 1 ? 0.14 : lane == 2 ? 0.08 : 0.22);
            const qreal clipW = gridWidth * (lane == 0 ? 0.94 : lane == 1 ? 0.70 : lane == 2 ? 0.80 : 0.73);
            const QRectF clip(clipX, top + 5, clipW, std::max<qreal>(15, laneHeight - 10));
            QLinearGradient gradient(clip.topLeft(), clip.topRight());
            QColor fill = colors[static_cast<std::size_t>(lane)];
            fill.setAlpha(52);
            gradient.setColorAt(0.0, fill);
            fill.setAlpha(22);
            gradient.setColorAt(1.0, fill);
            painter.setBrush(gradient);
            painter.setPen(QPen(colors[static_cast<std::size_t>(lane)], 1.0));
            painter.drawRoundedRect(clip, 5, 5);

            const qreal center = clip.center().y();
            const qreal amplitude = clip.height() * 0.36;
            painter.setPen(QPen(colors[static_cast<std::size_t>(lane)].lighter(112), 1.0));
            const int columns = std::max(24, static_cast<int>(clip.width() / 3.0));
            for (int column = 0; column < columns; ++column) {
                const qreal t = static_cast<qreal>(column) / static_cast<qreal>(columns);
                const qreal rhythm = std::abs(std::sin((t * (lane == 0 ? 40.0 : 17.0) + lane) * 3.14159));
                const qreal detail = 0.22 + 0.78 * std::abs(std::sin(t * 73.0 + lane * 1.7));
                const qreal half = amplitude * rhythm * detail;
                const qreal x = clip.left() + 4.0 + t * (clip.width() - 8.0);
                painter.drawLine(QPointF(x, center - half), QPointF(x, center + half));
            }
        }

        const qreal playheadX = area.left() + labelWidth + gridWidth * 0.52;
        painter.setPen(QPen(QColor("#F3F6F8"), 1.4));
        painter.drawLine(QPointF(playheadX, area.top() + 18),
                         QPointF(playheadX, area.bottom() - 2));
        QPolygonF marker;
        marker << QPointF(playheadX - 5, area.top() + 16)
               << QPointF(playheadX + 5, area.top() + 16)
               << QPointF(playheadX, area.top() + 24);
        painter.setBrush(QColor("#F3F6F8"));
        painter.setPen(Qt::NoPen);
        painter.drawPolygon(marker);

        painter.setPen(QPen(QColor("#304553"), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(area, 8, 8);
    }
};

class StudioSpectrumPreview final : public QWidget {
public:
    explicit StudioSpectrumPreview(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("studioSpectrumPreview"));
        setMinimumHeight(205);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAccessibleName(QStringLiteral("Spectral waveform and grain morph visual preview"));
        setAccessibleDescription(QStringLiteral(
            "Decorative visual field for the workstation concept, not a measured audio signal."));
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QRectF area = QRectF(rect()).adjusted(1, 1, -1, -1);
        painter.fillRect(area, QColor("#0B1721"));

        for (int x = 0; x <= 10; ++x) {
            const qreal gx = area.left() + area.width() * x / 10.0;
            painter.setPen(QPen(QColor(70, 103, 122, 38), 0.8));
            painter.drawLine(QPointF(gx, area.top()), QPointF(gx, area.bottom()));
        }
        for (int y = 0; y <= 6; ++y) {
            const qreal gy = area.top() + area.height() * y / 6.0;
            painter.setPen(QPen(QColor(70, 103, 122, 38), 0.8));
            painter.drawLine(QPointF(area.left(), gy), QPointF(area.right(), gy));
        }

        const qreal center = area.center().y();
        const qreal amplitude = area.height() * 0.36;
        const std::array<QColor, 5> colors{
            QColor("#4CCFD7"), QColor("#62B7E8"), QColor("#8D9BEA"),
            QColor("#C18DE8"), QColor("#E9BD86")
        };
        for (int layer = 0; layer < 5; ++layer) {
            QPainterPath wave;
            for (int sample = 0; sample <= 420; ++sample) {
                const qreal t = static_cast<qreal>(sample) / 420.0;
                const qreal x = area.left() + t * area.width();
                const qreal envelopeA = std::exp(-std::pow((t - 0.32) / 0.21, 2.0));
                const qreal envelopeB = std::exp(-std::pow((t - 0.72) / 0.24, 2.0));
                const qreal envelope = 0.14 + 0.74 * std::max(envelopeA, envelopeB);
                const qreal phase = t * (31.0 + layer * 2.2) + layer * 0.38;
                const qreal signal = std::sin(phase * 6.28318)
                    * (0.64 + 0.22 * std::sin(t * 6.28318 * (2.0 + layer)));
                const qreal spread = (1.0 - static_cast<qreal>(layer) * 0.105);
                const qreal y = center + signal * envelope * amplitude * spread;
                if (sample == 0) wave.moveTo(x, y);
                else wave.lineTo(x, y);
            }
            QColor color = colors[static_cast<std::size_t>(layer)];
            color.setAlpha(74 + layer * 25);
            painter.setPen(QPen(color, layer == 2 ? 2.0 : 1.25,
                                Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.drawPath(wave);
        }

        for (int point = 0; point < 110; ++point) {
            const qreal t = std::fmod(point * 0.61803398875, 1.0);
            const qreal x = area.left() + t * area.width();
            const qreal envelope = 0.18 + 0.82 * std::exp(-std::pow((t - 0.55) / 0.30, 2.0));
            const qreal y = center + (std::sin(point * 2.41) * area.height() * 0.30 * envelope);
            const int radius = point % 7 == 0 ? 3 : 1;
            QColor dot = colors[static_cast<std::size_t>(point % 5)];
            dot.setAlpha(point % 3 == 0 ? 145 : 76);
            painter.setPen(Qt::NoPen);
            painter.setBrush(dot);
            painter.drawEllipse(QPointF(x, y), radius, radius);
        }

        painter.setPen(QPen(QColor("#304553"), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(area, 8, 8);
    }
};


class ParametersUndoCommand final : public QUndoCommand {
public:
    using Apply = std::function<void(const ventu::Parameters&)>;

    ParametersUndoCommand(Apply apply, ventu::Parameters before,
                          ventu::Parameters after, const QString& label)
        : apply_(std::move(apply)), before_(std::move(before)), after_(std::move(after)) {
        setText(label);
    }

    void undo() override { apply_(before_); }
    void redo() override { apply_(after_); }

private:
    Apply apply_;
    ventu::Parameters before_;
    ventu::Parameters after_;
};

QString q(const std::string& value) { return QString::fromUtf8(value.c_str()); }

QString preferredInstalledFont(const QStringList& preferred, const QString& fallback) {
    const QStringList installed = QFontDatabase().families();
    for (const QString& candidate : preferred) {
        for (const QString& family : installed) {
            if (family.compare(candidate, Qt::CaseInsensitive) == 0) return family;
        }
    }
    return fallback;
}
std::filesystem::path pathFromQString(const QString& value) {
    const QByteArray bytes = value.toUtf8();
    const auto* first = reinterpret_cast<const char8_t*>(bytes.constData());
    return std::filesystem::path(std::u8string(first, first + bytes.size()));
}
QString pathToQString(const std::filesystem::path& value) {
#ifdef _WIN32
    return QString::fromStdWString(value.wstring());
#else
    const auto utf8 = value.u8string();
    return QString::fromUtf8(reinterpret_cast<const char*>(utf8.data()), static_cast<qsizetype>(utf8.size()));
#endif
}
QStringList styleNames() {
    return {"Boom Bap", "East Coast", "Harlem Dip-Trap", "G-Unit", "Modern Trap",
            "Atlanta Trap", "UK Drill", "UK Grime", "Memphis", "Jazz Rap", "G-Funk",
            "Boom Trap", "Cripple Trill", "Billionaire Golden Era"};
}
QStringList targetNames() { return {"Полный луп", "Мелодия", "Ударные", "Бас", "One-shot kit"}; }
QStringList scaleNames() { return {"Natural Minor", "Harmonic Minor", "Dorian", "Phrygian", "Major", "Minor Pentatonic"}; }
QStringList samplerNames() { return {"Clean", "MPC 2500", "MPC 3000XL", "MPC 5000"}; }
QStringList timbreNames() { return {"Keys", "Bell", "Pluck", "Organ", "Brass", "Strings", "Procedural (VTI)"}; }
QStringList keyNames() { return {"C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"}; }
QStringList rateNames() { return {"22050", "44100", "48000", "96000", "192000"}; }

QString preferredInstalledFont(const QStringList& preferred, const QString& fallback) {
    const QFontDatabase database;
    const QStringList installed = database.families();
    for (const QString& candidate : preferred) {
        for (const QString& family : installed) {
            if (family.compare(candidate, Qt::CaseInsensitive) == 0) {
                return family;
            }
        }
    }
    return fallback;
}

void setCombo(QComboBox* combo, const QString& value) {
    const int index = combo->findText(value, Qt::MatchFixedString);
    if (index >= 0) combo->setCurrentIndex(index);
}

QWidget* makeCard(const QString& title, QLayout* content) {
    auto* card = new ventu::ui_materials::MaterialGroupBox(title);
    card->setLayout(content);
    return card;
}

ventu::ui_materials::MaterialPalette materialPaletteForTheme(const QString& themeId) {
    const auto theme = themeId == QStringLiteral("studio")
        ? mora::ui::Theme::Studio
        : themeId == QStringLiteral("moss")
        ? mora::ui::Theme::Mosscore
        : themeId == QStringLiteral("lobster")
            ? mora::ui::Theme::LobsterNoir
            : themeId == QStringLiteral("imperial")
                ? mora::ui::Theme::Imperial
                : themeId == QStringLiteral("dark")
                    ? mora::ui::Theme::Dark
                    : themeId == QStringLiteral("light")
                        ? mora::ui::Theme::Light
                        : mora::ui::Theme::Amber;
    const auto colors = mora::ui::palette(theme);
    return {
        QColor(QString::fromLatin1(colors.page)),
        QColor(QString::fromLatin1(colors.surface)),
        QColor(QString::fromLatin1(colors.ink)),
        QColor(QString::fromLatin1(colors.secondary)),
        QColor(QString::fromLatin1(colors.border)),
        QColor(QString::fromLatin1(colors.accent)),
        QColor(QString::fromLatin1(colors.accentHover)),
        QColor(QString::fromLatin1(colors.focus))
    };
}

void applyMaterialPalette(QWidget* root,
                          const ventu::ui_materials::MaterialPalette& palette) {
    if (!root) return;
    if (auto* materialSurface =
            dynamic_cast<ventu::ui_materials::MaterialSurface*>(root)) {
        materialSurface->setMaterialPalette(palette);
    }
    for (QWidget* child : root->findChildren<QWidget*>()) {
        if (auto* materialSurface =
                dynamic_cast<ventu::ui_materials::MaterialSurface*>(child)) {
            materialSurface->setMaterialPalette(palette);
        }
    }
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("VentuSample — рабочая станция аудиопаков");
    setMinimumSize(fitLandscapeWindow(QSize(680, 460)));
    resize(fitLandscapeWindow(QSize(1480, 880)));
    buildUi();
    ventu::ui_ux::applyAccessibleDefaults(this);
    loadSettings();
    if (draperyBanner_) draperyBanner_->setMotionPreferences(motionPreferences_);

    const QString moraTheme = qEnvironmentVariable("MORA_THEME_MODE").trimmed().toLower();
    const int requestedTheme = themeBox_->findData(moraTheme);
    if (requestedTheme >= 0) {
        themeBox_->setCurrentIndex(requestedTheme);
        saveSettings();
    }

    applyTheme();
}

MainWindow::~MainWindow() {
    cancelRequested_.store(true, std::memory_order_relaxed);
    if (worker_.joinable()) worker_.join();
}

void MainWindow::addChoice(QComboBox* combo, const QStringList& labels, int selected,
                           const QString& accessibleName) {
    combo->addItems(labels);
    const int lastIndex = labels.isEmpty() ? 0 : static_cast<int>(labels.size()) - 1;
    combo->setCurrentIndex(std::clamp(selected, 0, lastIndex));
    combo->setMinimumHeight(44);
    if (!accessibleName.isEmpty()) combo->setAccessibleName(accessibleName);
}

QSlider* MainWindow::addSliderRow(QGridLayout* grid, int row, const QString& label,
                                   int min, int max, int value, QLabel** valueLabel) {
    auto* text = new QLabel(label);
    auto* slider = new ventu::ui_materials::MaterialSlider(Qt::Horizontal);
    slider->setRange(min, max);
    slider->setValue(value);
    slider->setAccessibleName(label);
    slider->setAccessibleDescription(QString("Точная настройка: %1").arg(label));
    text->setBuddy(slider);
    slider->setMinimumHeight(44);
    auto* valueText = new QLabel(QString::number(value));
    valueText->setObjectName("instrumentReadout");
    valueText->setMinimumWidth(48);
    valueText->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(text, row, 0);
    grid->addWidget(slider, row, 1);
    grid->addWidget(valueText, row, 2);
    *valueLabel = valueText;
    connect(slider, &QSlider::valueChanged, valueText, [valueText](int next) {
        valueText->setText(QString::number(next));
    });
    return slider;
}

void MainWindow::showControlCenter() {
    const QString repositoryRoot = ControlCenterDialog::discoverRepositoryRoot();
    ControlCenterDialog dialog(repositoryRoot, this);
    if (!dialog.isValid()) {
        QMessageBox::warning(this, QStringLiteral("VentuSample · Control Center"), dialog.errorString());
        return;
    }
    dialog.exec();
}

void MainWindow::buildUi() {
    auto* dawMenu = menuBar()->addMenu("DAW / Аранжировка");
    dawMenu->addAction("Открыть Ventu DAW", this, [this] {
        if (tabs_ && dawTabIndex_ >= 0) {
            tabs_->setCurrentIndex(dawTabIndex_);
        } else {
            QMessageBox::information(this, "Ventu DAW",
                "Вкладка DAW доступна при сборке с Qt 6 Multimedia.");
        }
    });
#ifdef VENTU_HAS_DAW_STUDIO
    dawMenu->addAction("Открыть Ventu Live DAW · UTKA Master Suite 5…", this, [this] {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Ventu Live DAW · UTKA Master Suite 5"));
        dialog.resize(1600, 900);
        auto* layout = new QVBoxLayout(&dialog);
        auto* studio = new ventu::daw::DawStudioWidget(&dialog);
        layout->addWidget(studio);
        dialog.exec();
    });
#endif

    auto* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction("Выбрать папку экспорта…", this, [this] {
        const QString directory = QFileDialog::getExistingDirectory(
            this, "Папка экспорта", outputPath_ ? outputPath_->text() : QString());
        if (!directory.isEmpty() && outputPath_) outputPath_->setText(directory);
    });
    fileMenu->addAction("Экспортировать MIDI…", this, &MainWindow::exportMidi);
    fileMenu->addAction("Анализировать WAV-источник…", this, &MainWindow::analyzeWavSource);

    auto* presetMenu = menuBar()->addMenu("Пресеты");
    presetMenu->addAction("Загрузить пресет…", this, &MainWindow::loadPreset);
    presetMenu->addAction("Сохранить пресет…", this, &MainWindow::savePreset);
    presetMenu->addSeparator();
    presetMenu->addAction("Сохранить текущие параметры в слот A", this, &MainWindow::capturePresetA);
    presetMenu->addAction("Сохранить текущие параметры в слот B", this, &MainWindow::capturePresetB);
    presetMenu->addAction("Переключить слоты A / B", this, &MainWindow::switchPresetSlots);

    undoStack_ = new QUndoStack(this);
    auto* editMenu = menuBar()->addMenu("Изменить");
    auto* cutAction = editMenu->addAction("Вырезать");
    cutAction->setShortcut(QKeySequence::Cut);
    connect(cutAction, &QAction::triggered, this, [this] {
        QWidget* focus = QApplication::focusWidget();
        if (auto* line = qobject_cast<QLineEdit*>(focus)) line->cut();
        else if (auto* text = qobject_cast<QPlainTextEdit*>(focus)) text->cut();
    });
    auto* copyAction = editMenu->addAction("Копировать");
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, this, [this] {
        QWidget* focus = QApplication::focusWidget();
        if (auto* line = qobject_cast<QLineEdit*>(focus)) line->copy();
        else if (auto* text = qobject_cast<QPlainTextEdit*>(focus)) text->copy();
    });
    auto* pasteAction = editMenu->addAction("Вставить");
    pasteAction->setShortcut(QKeySequence::Paste);
    connect(pasteAction, &QAction::triggered, this, [this] {
        QWidget* focus = QApplication::focusWidget();
        if (auto* line = qobject_cast<QLineEdit*>(focus)) line->paste();
        else if (auto* text = qobject_cast<QPlainTextEdit*>(focus)) text->paste();
    });
    auto* selectAllAction = editMenu->addAction("Выделить всё");
    selectAllAction->setShortcut(QKeySequence::SelectAll);
    connect(selectAllAction, &QAction::triggered, this, [this] {
        QWidget* focus = QApplication::focusWidget();
        if (auto* line = qobject_cast<QLineEdit*>(focus)) line->selectAll();
        else if (auto* text = qobject_cast<QPlainTextEdit*>(focus)) text->selectAll();
    });
    editMenu->addSeparator();
    auto* undoAction = undoStack_->createUndoAction(this, "Отменить применение пресета");
    undoAction->setShortcut(QKeySequence::Undo);
    editMenu->addAction(undoAction);
    auto* redoAction = undoStack_->createRedoAction(this, "Повторить применение пресета");
    redoAction->setShortcut(QKeySequence::Redo);
    editMenu->addAction(redoAction);

    auto* viewMenu = menuBar()->addMenu("Вид и навигация");
    viewMenu->addAction("Открыть командную палитру…", this, &MainWindow::showCommandPalette);
    viewMenu->addAction("Открыть нативный Control Center…", this, &MainWindow::showControlCenter);
    viewMenu->addSeparator();
    viewMenu->addAction("Увеличить интерфейс", this, [this] { adjustInterfaceFont(1); });
    viewMenu->addAction("Уменьшить интерфейс", this, [this] { adjustInterfaceFont(-1); });
    viewMenu->addAction("Сбросить размер интерфейса", this, &MainWindow::resetInterfaceFont);
    viewMenu->addSeparator();
    viewMenu->addAction("Показать / скрыть список файлов", this, [this] {
        if (filesList_) filesList_->setVisible(!filesList_->isVisible());
    });
    viewMenu->addAction("Показать / скрыть журнал", this, [this] {
        if (log_) log_->setVisible(!log_->isVisible());
    });

    auto* structureMenu = menuBar()->addMenu("Структура и объекты");
    connect(structureMenu, &QMenu::aboutToShow, this, [this, structureMenu] {
        structureMenu->clear();
        if (!tabs_ || tabs_->count() == 0) {
            auto* unavailable = structureMenu->addAction("Разделы ещё не загружены");
            unavailable->setEnabled(false);
            return;
        }
        for (int index = 0; index < tabs_->count(); ++index) {
            const QString label = tabs_->tabText(index);
            auto* action = structureMenu->addAction(label);
            action->setCheckable(true);
            action->setChecked(index == tabs_->currentIndex());
            connect(action, &QAction::triggered, this, [this, index] {
                if (tabs_ && index < tabs_->count()) tabs_->setCurrentIndex(index);
            });
        }
    });

    auto* processMenu = menuBar()->addMenu("Процесс и выполнение");
    processMenu->addAction("Создать sample pack", this, &MainWindow::startGeneration);
    processMenu->addAction("Создать полноценную композицию (C# Music Engine)…",
                           this, &MainWindow::startFullSongGeneration);

    auto* analysisMenu = menuBar()->addMenu("Диагностика и анализ");
    analysisMenu->addAction("Перейти к единой стойке плагинов…", this, [this] {
        if (tabs_ && workstationTabIndex_ >= 0)
            tabs_->setCurrentIndex(workstationTabIndex_);
    });
    analysisMenu->addAction("Проверить качество WAV…", this, [this] {
        const QString selected = QFileDialog::getOpenFileName(
            this, "Проверить качество сэмпла или звука", lastOutputDirectory_,
            "Поддерживаемый WAV (*.wav *.wave)");
        if (selected.isEmpty()) return;

        ventu::AudioSuiteBuffer imported;
        std::string error;
        if (!ventu::loadWav(pathFromQString(selected), imported, error)) {
            QMessageBox::warning(this, "Ventu Quality Gate",
                                 "Не удалось прочитать WAV:\n" + q(error));
            return;
        }

        ventu::AudioBuffer audio;
        audio.sampleRate = imported.sampleRate;
        audio.channels = 2;
        audio.samples.reserve(imported.frames() * 2u);
        for (std::size_t frame = 0u; frame < imported.frames(); ++frame) {
            audio.samples.push_back(imported.left[frame]);
            audio.samples.push_back(imported.right[frame]);
        }

        const auto report = ventu::analyzeSampleQuality(audio);
        QString details = QString(
            "%1\nТехнический индекс: %2/100 (%3)\n"
            "Формат: %4 Hz · %5 ch · %6 кадров · %7 s\n"
            "Peak: %8 dBFS · True peak estimate: %9 dBTP\n"
            "RMS: %10 dBFS · Crest: %11 dB\n"
            "DC offset: %12 · Clipping ratio: %13\n"
            "LUFS: %14\n"
            "Stereo correlation: %15\n"
            "Mono fold-down RMS ratio: %16\n"
            "Spectral centroid: %17 Hz · Flatness: %18\n"
            "Проверочных проходов: %19 (лимит %20) · Сходимость: %21\n"
            "Результат относится к техническому качеству сигнала, а не к субъективной музыкальности."
        )
            .arg(report.passed ? QStringLiteral("ПРОВЕРКА ПРОЙДЕНА") : QStringLiteral("ТРЕБУЕТ ВНИМАНИЯ"))
            .arg(report.technicalScore)
            .arg(QString::fromLatin1(ventu::toString(report.grade)))
            .arg(report.sampleRate)
            .arg(report.channels)
            .arg(static_cast<qulonglong>(report.frames))
            .arg(report.durationSeconds, 0, 'f', 3)
            .arg(report.samplePeakDbfs, 0, 'f', 2)
            .arg(report.truePeakDbtp, 0, 'f', 2)
            .arg(report.rmsDbfs, 0, 'f', 2)
            .arg(report.crestDb, 0, 'f', 2)
            .arg(report.dcOffset, 0, 'f', 6)
            .arg(report.clippingRatio, 0, 'f', 8)
            .arg(report.integratedLufs.has_value()
                ? QString::number(*report.integratedLufs, 'f', 2) + " LUFS"
                : QStringLiteral("не рассчитан (короткий сигнал / gate)"))
            .arg(report.stereoCorrelationValid
                ? QString::number(report.stereoCorrelation, 'f', 3) : QStringLiteral("не применимо"))
            .arg(report.monoFoldDownAvailable
                ? QString::number(report.monoFoldDownRmsRatio, 'f', 3) : "не применимо")
            .arg(report.spectrum.valid
                ? QString::number(report.spectrum.centroidHz, 'f', 1) : QStringLiteral("н/д"))
            .arg(report.spectrum.valid
                ? QString::number(report.spectrum.flatness, 'f', 3) : "н/д")
            .arg(report.roundsExecuted)
            .arg(static_cast<qulonglong>(report.requestedRoundBudget))
            .arg(report.converged ? QStringLiteral("да") : QStringLiteral("нет"));

        if (!report.valid) details += "\nПричина: " + q(report.message);
        for (const auto& issue : report.issues) {
            details += "\n\n[" + QString::fromLatin1(ventu::toString(issue.severity)) +
                "] " + q(issue.code) + "\n" + q(issue.message) +
                "\nРекомендация: " + q(issue.recommendation);
        }

        appendLog(QString("QUALITY GATE · %1 · %2/100 · %3 pass(es)")
            .arg(QFileInfo(selected).fileName())
            .arg(report.technicalScore)
            .arg(report.roundsExecuted));
        if (report.passed) {
            QMessageBox::information(this, "Ventu Quality Gate", details);
        } else {
            QMessageBox::warning(this, "Ventu Quality Gate", details);
        }
    });
    analysisMenu->addAction("Очистить журнал", this, [this] {
        if (log_) log_->clear();
    });
    auto* oneKnobAction = toolsMenu->addAction("ONE — Post / Mix / Master…", this, [this] {
        ventu::OneKnobDialog dialog(this);
        dialog.exec();
    });
    oneKnobAction->setShortcut(QKeySequence("Ctrl+Shift+M"));

    auto* ioMenu = menuBar()->addMenu("Устройства и ввод-вывод");
#if defined(VENTU_HAS_QT_MULTIMEDIA)
    auto* playerAction = ioMenu->addAction("Открыть аудиоплеер…", this, [this] {
        ventu::AudioPlayerDialog dialog(this);
        dialog.exec();
    });
    playerAction->setShortcut(QKeySequence("Ctrl+Shift+P"));
    ioMenu->addSeparator();
#endif
    ioMenu->addAction("Выбрать исходный сэмпл…", this, [this] {
        const QString source = QFileDialog::getOpenFileName(
            this,
            "Исходный сэмпл",
            sourceSamplePath_ ? sourceSamplePath_->text() : QString(),
            "WAV audio (*.wav *.WAV);;All files (*.*)");
        if (!source.isEmpty() && sourceSamplePath_) sourceSamplePath_->setText(source);
    });
    ioMenu->addAction("Выбрать папку экспорта…", this, [this] {
        const QString directory = QFileDialog::getExistingDirectory(
            this, "Папка экспорта", outputPath_ ? outputPath_->text() : QString());
        if (!directory.isEmpty() && outputPath_) outputPath_->setText(directory);
    });

    auto* viewMenu = menuBar()->addMenu("Вид");
    viewMenu->addAction("Настройки движения…", this, &MainWindow::showMotionSettings);
    viewMenu->addSeparator();
    viewMenu->addAction("Сохранить снимок представления", this, &MainWindow::saveViewSnapshot);
    restoreViewAction_ = viewMenu->addAction("Восстановить снимок представления", this, &MainWindow::restoreViewSnapshot);
    restoreViewAction_->setEnabled(false);
    pluginsMenu->addSeparator();
    pluginsMenu->addAction("Менеджер плагинов…", this, [this] { showPlugins(); });
    pluginsMenu->addAction("AETHER-ANAS // CINEFORGE Hollywood Stem Engine…", this, [this] {
        CineForgeDialog dialog(this);
        dialog.exec();
    });
    extensionsMenu->addAction("Creative Pack Foundry — Game / OS / App…", this, [this] {
        CreativePackDialog dialog(this);
        dialog.exec();
    });
    extensionsMenu->addAction("Stochastic Router · финальная стадия", this, [this] {
        if (tabs_ && workstationTabIndex_ >= 0)
            tabs_->setCurrentIndex(workstationTabIndex_);
    });
    extensionsMenu->addAction("Единая стойка плагинов · 332 процессора", this, [this] {
        if (tabs_ && workstationTabIndex_ >= 0)
            tabs_->setCurrentIndex(workstationTabIndex_);
    });
    extensionsMenu->addAction("CRATE Sample Intelligence & MPC Workbench…", this, [this] {
        SampleWorkbenchDialog dialog(this);
        dialog.exec();
    });
    for (const auto& plugin : pluginManager_.plugins()) {
        const QString id = QString::fromStdString(plugin.id);
        extensionsMenu->addAction(QString::fromStdString(plugin.name), this, [this, id] {
            showPlugins(id);
        });
    }

    auto* helpMenu = menuBar()->addMenu("Справка и система");
    helpMenu->addAction("О VentuSample", this, [this] {
        QMessageBox::about(
            this,
            "VentuSample",
            "VentuSample — рабочая среда генерации sample packs, MIDI-экспорта и локальной аудиообработки.");
    });

    auto* central = new ventu::ui_materials::MaterialChassis(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(12, 8, 12, 8);
    root->setSpacing(8);

    auto* brandStripe = new QWidget(central);
    brandStripe->setObjectName("brandStripe");
    brandStripe->setFixedHeight(5);
    auto* brandStripeLayout = new QHBoxLayout(brandStripe);
    brandStripeLayout->setContentsMargins(0, 0, 0, 0);
    brandStripeLayout->setSpacing(0);
    for (const QString& color : {
             QStringLiteral("#FFD700"),
             QStringLiteral("#D8D8D8"),
             QStringLiteral("#FFD700")
         }) {
        auto* segment = new QFrame(brandStripe);
        segment->setFrameShape(QFrame::NoFrame);
        segment->setStyleSheet(QStringLiteral("background-color: %1; border: 0;").arg(color));
        brandStripeLayout->addWidget(segment, 1);
    }
    root->addWidget(brandStripe);

    auto* header = new QHBoxLayout();
    auto* brand = new QVBoxLayout();
    const QString brandFont = preferredInstalledFont(
        {QStringLiteral("Segoe UI Variable"), QStringLiteral("Segoe UI Semibold"), QStringLiteral("Segoe UI")},
        QStringLiteral("Arial"));
    auto* title = new QLabel("VENTUSAMPLE");
    title->setFont(QFont(brandFont, 18, QFont::DemiBold));
    title->setObjectName("brandTitle");
    brandSubtitle_ = new QLabel("SAMPLE GENERATION  /  MULTITRACK DAW  /  MIX + MASTER");
    brandSubtitle_->setObjectName("brandSubtitle");
    brand->addWidget(title);
    brand->addWidget(brandSubtitle_);
    header->addLayout(brand);
    header->addStretch();
    auto* homeButton = new ventu::ui_materials::MaterialButton(
        QStringLiteral("STUDIO HOME"), central);
    auto* liveDawButton = new ventu::ui_materials::MaterialButton(
        QStringLiteral("LIVE DAW"), central);
    auto* dspRackButton = new ventu::ui_materials::MaterialButton(
        QStringLiteral("DSP RACK"), central);
    for (auto* button : {homeButton, liveDawButton, dspRackButton}) {
        button->setObjectName(QStringLiteral("studioHeaderAction"));
        button->setMinimumHeight(36);
        button->setMaximumHeight(40);
    }
    header->addWidget(homeButton);
    header->addWidget(liveDawButton);
    header->addWidget(dspRackButton);
    connect(homeButton, &QPushButton::clicked, this, [this] {
        if (tabs_) tabs_->setCurrentIndex(0);
    });
    connect(liveDawButton, &QPushButton::clicked, this, [this] {
        if (tabs_ && dawTabIndex_ >= 0) tabs_->setCurrentIndex(dawTabIndex_);
    });
    connect(dspRackButton, &QPushButton::clicked, this, [this] {
        if (tabs_ && workstationTabIndex_ >= 0) tabs_->setCurrentIndex(workstationTabIndex_);
    });
    themeBox_ = new QComboBox();
    themeBox_->addItem("Ventu Studio · graphite / cyan / champagne", "studio");
    themeBox_->addItem("Mora · чёрный / золотой", "mora");
    themeBox_->addItem("MOSSCORE · лес / лайм", "moss");
    themeBox_->addItem("Lobster Noir · винил / янтарь", "lobster");
    themeBox_->addItem("Imperial Noir · золотая", "imperial");
    themeBox_->addItem("Светлая", "light");
    themeBox_->addItem("Тёмная", "dark");
    themeBox_->setAccessibleName("Цветовая схема");
    themeBox_->setMinimumHeight(44);
    header->addWidget(themeBox_, 0, Qt::AlignVCenter);
    beatIndicator_ = new QLabel("● BPM SYNC");
    beatIndicator_->setObjectName("beatIndicator");
    beatIndicator_->setVisible(false);
    header->addWidget(beatIndicator_, 0, Qt::AlignVCenter);
    root->addLayout(header);
    root->addWidget(new VentuSignalGraphic(central));

    draperyBanner_ = new ventu::ui_motion::DraperyBanner(central);
    root->addWidget(draperyBanner_);

    auto* hero = new QHBoxLayout();
    auto* heroText = new QVBoxLayout();
    auto* heroTitle = new QLabel("Собери собственный звук.");
    heroTitle->setFont(QFont(sectionFont, 18, QFont::DemiBold));
    heroTitle->setObjectName("heroTitle");
    auto* heroSub = new QLabel("Создавайте лупы, мелодии, ударные паттерны, басовые партии и наборы одиночных сэмплов по точным параметрам.");
    heroSub->setObjectName("heroSubtitle");
    heroSub->setWordWrap(true);
    heroText->addWidget(heroTitle);
    heroText->addWidget(heroSub);
    hero->addLayout(heroText, 1);
    auto* badge = new QLabel("ЛОКАЛЬНО  •  WAV PCM24 DEFAULT  •  ПОВТОРЯЕМОЕ ЗЕРНО");
    badge->setObjectName("statusPill");
    badge->setAlignment(Qt::AlignCenter);
    hero->addWidget(badge, 0, Qt::AlignVCenter);
    root->addLayout(hero);

    auto* tabs = new QTabWidget();
    tabs->setDocumentMode(true);
    tabs->tabBar()->setMovable(false);
    tabs_ = tabs;
    auto* studio = new QWidget();
    auto* studioLayout = new QVBoxLayout(studio);
    studioLayout->setContentsMargins(4, 6, 4, 4);
    studioLayout->setSpacing(8);
    auto* generatorPages = new QTabWidget(studio);
    generatorPages->setObjectName(QStringLiteral("generatorPages"));
    auto* setupPage = new QWidget(generatorPages);
    auto* setupLayout = new QVBoxLayout(setupPage);
    setupLayout->setContentsMargins(8, 8, 8, 8);
    setupLayout->setSpacing(8);
    auto* sourcePage = new QWidget(generatorPages);
    auto* sourceLayout = new QVBoxLayout(sourcePage);
    sourceLayout->setContentsMargins(8, 8, 8, 8);
    sourceLayout->setSpacing(10);
    auto* renderPage = new QWidget(generatorPages);
    auto* renderLayout = new QVBoxLayout(renderPage);
    renderLayout->setContentsMargins(8, 8, 8, 8);
    renderLayout->setSpacing(10);

    auto* musicalGrid = new QGridLayout();
    musicalGrid->setHorizontalSpacing(14);
    musicalGrid->setVerticalSpacing(10);
    styleBox_ = new QComboBox(); addChoice(styleBox_, styleNames(), 1, "Стиль генерации");
    targetBox_ = new QComboBox(); addChoice(targetBox_, targetNames(), 0, "Тип создаваемого материала");
    keyBox_ = new QComboBox(); addChoice(keyBox_, keyNames(), 0, "Тональность");
    scaleBox_ = new QComboBox(); addChoice(scaleBox_, scaleNames(), 0, "Музыкальный лад");
    samplerBox_ = new QComboBox(); addChoice(samplerBox_, samplerNames(), 2, "Профиль семплера");
    timbreBox_ = new QComboBox(); addChoice(timbreBox_, timbreNames(), 0, "Тембр");
    rateBox_ = new QComboBox(); addChoice(rateBox_, rateNames(), 3, "Частота дискретизации");
    exportFormatBox_ = new QComboBox();
    addChoice(exportFormatBox_, {"PCM16", "PCM24", "Float32"}, 1, "Формат WAV-экспорта");

    const auto addField = [musicalGrid](int row, int col, const QString& label, QWidget* field) {
        auto* text = new QLabel(label);
        text->setObjectName("fieldLabel");
        musicalGrid->addWidget(text, row * 2, col);
        musicalGrid->addWidget(field, row * 2 + 1, col);
    };
    addField(0, 0, "ЖАНРОВЫЙ ПРОФИЛЬ", styleBox_);
    addField(0, 1, "ТИП РЕЗУЛЬТАТА", targetBox_);
    addField(1, 0, "ТОНАЛЬНОСТЬ", keyBox_);
    addField(1, 1, "ЛАД", scaleBox_);
    addField(2, 0, "СЭМПЛЕРНЫЙ ХАРАКТЕР", samplerBox_);
    addField(2, 1, "ТЕМБР МЕЛОДИИ", timbreBox_);
    addField(3, 0, "ЧАСТОТА ДИСКРЕТИЗАЦИИ", rateBox_);
    addField(3, 1, "ФОРМАТ WAV-ЭКСПОРТА", exportFormatBox_);


    auto* structureGrid = new QGridLayout();
    structureGrid->setVerticalSpacing(10);
    bpmSpin_ = new QSpinBox(); bpmSpin_->setRange(60, 190); bpmSpin_->setValue(93); bpmSpin_->setSuffix(" BPM");
    barsSpin_ = new QSpinBox(); barsSpin_->setRange(1, 16); barsSpin_->setValue(4); barsSpin_->setSuffix(" тактов");
    variationsSpin_ = new QSpinBox(); variationsSpin_->setRange(1, 32); variationsSpin_->setValue(8);
    seedSpin_ = new QSpinBox(); seedSpin_->setRange(0, 2147483647); seedSpin_->setValue(2500);
    snareOffsetSpin_ = new QSpinBox(); snareOffsetSpin_->setRange(-30, 30); snareOffsetSpin_->setValue(15); snareOffsetSpin_->setSuffix(" мс");
    ratioSpin_ = new QDoubleSpinBox(); ratioSpin_->setRange(1.0, 12.0); ratioSpin_->setSingleStep(0.5); ratioSpin_->setValue(4.0); ratioSpin_->setSuffix(":1");
    const auto addSpin = [structureGrid](int row, int col, const QString& label, QWidget* field) {
        auto* text = new QLabel(label);
        text->setObjectName("fieldLabel");
        text->setBuddy(field);
        field->setAccessibleName(label);
        structureGrid->addWidget(text, row * 2, col);
        structureGrid->addWidget(field, row * 2 + 1, col);
    };
    addSpin(0, 0, "ДЛИНА", barsSpin_);
    addSpin(0, 1, "ВАРИАЦИИ", variationsSpin_);
    addSpin(1, 0, "ЗЕРНО ВАРИАЦИИ", seedSpin_);
    addSpin(1, 1, "СМЕЩЕНИЕ МАЛОГО БАРАБАНА", snareOffsetSpin_);
    addSpin(2, 0, "КОЭФФИЦИЕНТ СЖАТИЯ ШИНЫ", ratioSpin_);
    setupLayout->addWidget(makeCard("01  /  SOUND PROFILE", musicalGrid));
    setupLayout->addStretch(1);

    auto* rhythmPage = new QWidget(generatorPages);
    auto* rhythmLayout = new QVBoxLayout(rhythmPage);
    rhythmLayout->setContentsMargins(8, 8, 8, 8);
    rhythmLayout->addWidget(makeCard("TEMPO / SESSION GRID", structureGrid));
    auto* motionGrid = new QGridLayout();
    motionGrid->setVerticalSpacing(2);
    swingSlider_ = addSliderRow(motionGrid, 0, "Свинг", 50, 68, 58, &swingValue_);
    densitySlider_ = addSliderRow(motionGrid, 1, "Плотность", 0, 100, 64, &densityValue_);
    gritSlider_ = addSliderRow(motionGrid, 2, "Зернистость сэмплера", 0, 100, 22, &gritValue_);
    saturationSlider_ = addSliderRow(motionGrid, 3, "Сатурация", 0, 100, 24, &saturationValue_);
    stereoSlider_ = addSliderRow(motionGrid, 4, "Стерео", 0, 100, 72, &stereoValue_);
    rhythmLayout->addWidget(makeCard("GROOVE / TIMBRE MOTION", motionGrid));
    rhythmLayout->addStretch(1);

    auto* processingPage = new QWidget(generatorPages);
    auto* processingLayout = new QVBoxLayout(processingPage);
    processingLayout->setContentsMargins(8, 8, 8, 8);
    auto* filterGrid = new QGridLayout();
    filterGrid->setVerticalSpacing(2);
    hpSlider_ = addSliderRow(filterGrid, 0, "Верхний фильтр", 20, 300, 32, &hpValue_);
    lpSlider_ = addSliderRow(filterGrid, 1, "Нижний фильтр", 2000, 20000, 18000, &lpValue_);
    tripletCheck_ = new ventu::ui_materials::MaterialToggle("Тройные роллы хэтов"); tripletCheck_->setChecked(true);
    humanizeCheck_ = new ventu::ui_materials::MaterialToggle("Микрогуманизация ±2 мс"); humanizeCheck_->setChecked(true);
    dustCheck_ = new ventu::ui_materials::MaterialToggle("Виниловая фактура / шум транзиентов"); dustCheck_->setChecked(false);
    stochasticCheck_ = new ventu::ui_materials::MaterialToggle("Включить стохастическую цепь эффектов");
    stochasticCheck_->setToolTip("Меняет DSP-цепочку при офлайн-экспорте WAV. Realtime-аудиопоток не используется.");
    stochasticIntensitySlider_ = addSliderRow(filterGrid, 6, "Интенсивность стохастики", 0, 100, 45, &stochasticIntensityValue_);
    tpdfDitherCheck_ = new ventu::ui_materials::MaterialToggle("TPDF-дизеринг для integer PCM");
    tpdfDitherCheck_->setToolTip("Опциональный детерминированный шум квантования для PCM16/PCM24. Seed записывается в manifest.");
    midiExportCheck_ = new ventu::ui_materials::MaterialToggle("Экспортировать MIDI-события вместе с WAV");
    midiExportCheck_->setToolTip("Создаёт стандартный MIDI-файл из тех же детерминированных нот и ударных событий, что использовались при генерации аудио.");
    normalizePeakCheck_ = new ventu::ui_materials::MaterialToggle("Нормализовать True Peak при экспорте");
    normalizePeakCheck_->setToolTip("Использует 8x windowed-sinc оценку межсэмплового пика и целевой уровень dBTP.");
    masteringCheck_ = new ventu::ui_materials::MaterialToggle("Linked True-Peak Mastering · 4x");
    masteringCheck_->setChecked(true);
    masteringCheck_->setToolTip("Стерео-связанный lookahead limiter, DC removal и контролируемый low-cut; офлайн и детерминированно.");
    livingEnhancementCheck_ = new ventu::ui_materials::MaterialToggle("Living Enhancement · warmth / punch / width / de-harsh");
    livingEnhancementCheck_->setChecked(true);
    livingEnhancementCheck_->setToolTip("Умеренная oversampled сатурация, транзиентная динамика, M/S-ширина и защита пиков.");
    exportFormatBox_ = new QComboBox();
    addChoice(exportFormatBox_, {"PCM 16-bit", "PCM 24-bit · Recommended", "Float32"}, 1,
              "Формат WAV-экспорта");
    using ComboIndexSignal = void (QComboBox::*)(int);
    QObject::connect(exportFormatBox_,
        static_cast<ComboIndexSignal>(&QComboBox::currentIndexChanged), this,
        [this](int index) {
            const bool integerPcm = index != static_cast<int>(ventu::WavSampleFormat::Float32);
            tpdfDitherCheck_->setEnabled(integerPcm);
            if (!integerPcm) tpdfDitherCheck_->setChecked(false);
        });
    targetPeakSpin_ = new QDoubleSpinBox();
    targetPeakSpin_->setRange(-24.0, -0.3);
    targetPeakSpin_->setDecimals(1);
    targetPeakSpin_->setSingleStep(0.5);
    targetPeakSpin_->setValue(-1.0);
    targetPeakSpin_->setSuffix(" dBTP");
    targetPeakSpin_->setAccessibleName("Целевой True Peak dBTP");
    targetPeakSpin_->setEnabled(false);
    QObject::connect(normalizePeakCheck_, &QCheckBox::toggled,
                     targetPeakSpin_, &QDoubleSpinBox::setEnabled);
    filterGrid->addWidget(tpdfDitherCheck_, 7, 0, 1, 3);
    filterGrid->addWidget(new QLabel("ФОРМАТ ВЫХОДНОГО WAV"), 13, 0);
    filterGrid->addWidget(exportFormatBox_, 13, 1, 1, 2);
    filterGrid->addWidget(livingEnhancementCheck_, 14, 0, 1, 3);
    filterGrid->addWidget(masteringCheck_, 15, 0, 1, 3);
    stochasticTriggerBox_ = new QComboBox();
    addChoice(stochasticTriggerBox_, {"Весь файл", "Каждый такт", "Музыкальные транзиенты"}, 0, "Триггер стохастического эффекта");
    stochasticTopologyBox_ = new QComboBox();
    addChoice(stochasticTopologyBox_, {"Гибрид", "Последовательная", "Параллельная"}, 0, "Топология цепи эффектов");
    auto* stochasticPoolGroup = new ventu::ui_materials::MaterialGroupBox("ПУЛ ДОСТУПНЫХ DSP-ЭФФЕКТОВ");
    auto* stochasticPoolLayout = new QGridLayout(stochasticPoolGroup);
    const std::array<QString, 8> stochasticEffectNames{
        "Low-pass", "High-pass", "Saturator", "Bitcrusher",
        "Delay", "Reverb", "Ring mod", "Stereo width"
    };
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect) {
        stochasticPoolChecks_[effect] = new ventu::ui_materials::MaterialToggle(stochasticEffectNames[effect]);
        stochasticPoolChecks_[effect]->setChecked(true);
        stochasticPoolLayout->addWidget(stochasticPoolChecks_[effect],
            static_cast<int>(effect / 4u), static_cast<int>(effect % 4u));
    }
    filterGrid->addWidget(tripletCheck_, 2, 0, 1, 2);
    filterGrid->addWidget(humanizeCheck_, 3, 0, 1, 2);
    filterGrid->addWidget(dustCheck_, 4, 0, 1, 2);
    filterGrid->addWidget(stochasticCheck_, 5, 0, 1, 2);
    filterGrid->addWidget(new QLabel("ТРИГГЕР МУТАЦИИ"), 8, 0);
    filterGrid->addWidget(stochasticTriggerBox_, 8, 1, 1, 2);
    filterGrid->addWidget(stochasticPoolGroup, 9, 0, 1, 3);
    filterGrid->addWidget(new QLabel("ТОПОЛОГИЯ ЦЕПИ"), 10, 0);
    filterGrid->addWidget(stochasticTopologyBox_, 10, 1, 1, 2);
    filterGrid->addWidget(normalizePeakCheck_, 11, 0, 1, 2);
    filterGrid->addWidget(targetPeakSpin_, 11, 2);
    filterGrid->addWidget(midiExportCheck_, 12, 0, 1, 3);
    filterGrid->addWidget(masteringCheck_, 13, 0, 1, 3);
    filterGrid->addWidget(livingEnhancementCheck_, 14, 0, 1, 3);
    filterGrid->addWidget(new QLabel("ФОРМАТ WAV"), 15, 0);
    filterGrid->addWidget(exportFormatBox_, 15, 1, 1, 2);
    detailRow->addWidget(makeCard("04  /  ОБРАБОТКА И ДВИЖЕНИЕ", filterGrid), 1);
    studioLayout->addLayout(detailRow);

    auto* commandBar = new QFrame(studio);
    commandBar->setObjectName("studioCommandBar");
    auto* quickActions = new QHBoxLayout(commandBar);
    quickActions->setContentsMargins(10, 6, 10, 6);
    quickActions->setSpacing(8);
    responsiveQuickActionsLayout_ = quickActions;
    auto* saveProfileButton = new ventu::ui_materials::MaterialButton("Сохранить профиль");
    auto* loadProfileButton = new ventu::ui_materials::MaterialButton("Загрузить профиль");
    auto* pluginsButton = new ventu::ui_materials::MaterialButton("Плагины · 332");
    auto* motionButton = new ventu::ui_materials::MaterialButton("Настройки движения");
    for (auto* button : {saveProfileButton, loadProfileButton, pluginsButton, motionButton}) {
        button->setMinimumHeight(44);
    }
    quickActions->addWidget(saveProfileButton, 1);
    quickActions->addWidget(loadProfileButton, 1);
    quickActions->addWidget(pluginsButton, 1);
    quickActions->addWidget(motionButton, 1);
    renderLayout->addLayout(quickActions);

    auto* sourceGrid = new QGridLayout();
    sourceGrid_ = sourceGrid;
    sourceGrid->setHorizontalSpacing(12);
    sourceGrid->setVerticalSpacing(8);
    sourceSamplePath_ = new QLineEdit();
    sourceSamplePath_->setPlaceholderText("Необязательно: исходный WAV для нарезки и анализа Music DNA");
    sourceSamplePath_->setAccessibleName("Исходный WAV");
    sourceBrowseButton_ = new QPushButton("Загрузить WAV…");
    sourceMixSlider_ = new QSlider(Qt::Horizontal);
    sourceMixSlider_->setRange(0, 100);
    sourceMixSlider_->setValue(65);
    sourceMixValue_ = new QLabel("65");
    sourceMixValue_->setObjectName("instrumentReadout");
    sourceMixValue_->setMinimumWidth(35);
    sourcePitchSpin_ = new QSpinBox();
    sourcePitchSpin_->setRange(-12, 12);
    sourcePitchSpin_->setValue(0);
    sourcePitchSpin_->setSuffix(" полутонов");
    sourceChopGridBox_ = new QComboBox();
    addChoice(sourceChopGridBox_, {"4 / такт", "8 / такт", "16 / такт", "32 / такт"},
              0, "Количество срезов исходного WAV на такт");
    referenceInfluenceSlider_ = new QSlider(Qt::Horizontal);
    referenceInfluenceSlider_->setRange(0, 100);
    referenceInfluenceSlider_->setValue(75);
    referenceInfluenceSlider_->setAccessibleName("Сила влияния Music DNA");
    referenceInfluenceValue_ = new QLabel("75%");
    referenceInfluenceValue_->setMinimumWidth(42);
    analyzeReferenceButton_ = new QPushButton("Анализ Music DNA");
    applyReferenceButton_ = new QPushButton("Применить профиль");
    applyReferenceButton_->setEnabled(false);
    referenceAnalysisLabel_ = new QLabel("Референс ещё не проанализирован.");
    referenceAnalysisLabel_->setObjectName("mutedText");
    referenceAnalysisLabel_->setWordWrap(true);
    sourceGrid->addWidget(sourceSamplePath_, 0, 0, 1, 3);
    sourceGrid->addWidget(sourceBrowseButton_, 0, 3);
    sourceMixLabel_ = new QLabel("ДОЛЯ ИСХОДНОГО СЭМПЛА");
    sourceMixLabel_->setBuddy(sourceMixSlider_);
    sourceMixSlider_->setAccessibleName("Доля исходного сэмпла");
    sourceGrid->addWidget(sourceMixLabel_, 1, 0);
    sourceGrid->addWidget(sourceMixSlider_, 1, 1);
    sourceGrid->addWidget(sourceMixValue_, 1, 2);
    sourcePitchLabel_ = new QLabel("СДВИГ ВЫСОТЫ");
    sourcePitchLabel_->setBuddy(sourcePitchSpin_);
    sourcePitchSpin_->setAccessibleName("Сдвиг высоты в полутонах");
    sourceGrid->addWidget(sourcePitchLabel_, 1, 3);
    sourceGrid->addWidget(sourcePitchSpin_, 1, 4);
    sourceChopLabel_ = new QLabel("MPC CHOP GRID");
    sourceChopLabel_->setBuddy(sourceChopGridBox_);
    sourceGrid->addWidget(sourceChopLabel_, 2, 0);
    sourceGrid->addWidget(sourceChopGridBox_, 2, 1, 1, 2);
    sourceGrid->addWidget(analyzeReferenceButton_, 2, 3);
    sourceGrid->addWidget(applyReferenceButton_, 2, 4);
    referenceInfluenceLabel_ = new QLabel("ВЛИЯНИЕ РЕФЕРЕНСА");
    referenceInfluenceLabel_->setBuddy(referenceInfluenceSlider_);
    sourceGrid->addWidget(referenceInfluenceLabel_, 3, 0);
    sourceGrid->addWidget(referenceInfluenceSlider_, 3, 1);
    sourceGrid->addWidget(referenceInfluenceValue_, 3, 2);
    sourceGrid->addWidget(referenceAnalysisLabel_, 3, 3, 1, 2);
    sourceLayout->addWidget(makeCard("05  /  ИСХОДНЫЙ СЭМПЛ ДЛЯ НАРЕЗКИ", sourceGrid));

    auto* instrumentGrid = new QGridLayout();
    proceduralInstrumentPath_ = new QLineEdit();
    proceduralInstrumentPath_->setPlaceholderText("Необязательно: .vti-рецепт процедурного инструмента");
    proceduralInstrumentPath_->setAccessibleName("Рецепт процедурного инструмента VTI");
    auto* proceduralBrowse = new ventu::ui_materials::MaterialButton("Выбрать .VTI…");
    instrumentGrid->addWidget(proceduralInstrumentPath_, 0, 0, 1, 3);
    instrumentGrid->addWidget(proceduralBrowse, 0, 3);
    sourceLayout->addWidget(makeCard("06  /  ПРОЦЕДУРНЫЙ ИНСТРУМЕНТ", instrumentGrid));
    sourceLayout->addStretch(1);

    auto* exportCardLayout = new QVBoxLayout();
    auto* pathRow = new QHBoxLayout();
    responsiveExportPathLayout_ = pathRow;
    outputPath_ = new QLineEdit();
    outputPath_->setPlaceholderText("Папка экспорта WAV + manifest.json");
    outputPath_->setAccessibleName("Папка экспорта WAV и manifest");
    auto* browseButton = new ventu::ui_materials::MaterialButton("Выбрать папку…");
    pathRow->addWidget(outputPath_, 1);
    pathRow->addWidget(browseButton);
    exportCardLayout->addLayout(pathRow);
    auto* exportFormatRow = new QHBoxLayout();
    auto* exportFormatLabel = new QLabel("ФОРМАТ WAV");
    exportFormatBox_ = new QComboBox();
    exportFormatBox_->addItem("Float32 · максимум точности и запас уровня",
        static_cast<int>(ventu::WavSampleFormat::Float32));
    exportFormatBox_->addItem("PCM24 · финальный мастер / sample pack",
        static_cast<int>(ventu::WavSampleFormat::Pcm24));
    exportFormatBox_->addItem("PCM16 · совместимость",
        static_cast<int>(ventu::WavSampleFormat::Pcm16));
    exportFormatBox_->setAccessibleName("Формат экспортируемого WAV");
    exportFormatBox_->setToolTip(
        "Float32 сохраняет внутреннюю точность и сигнал выше 0 dBFS для дальнейшего мастеринга. "
        "PCM24 подходит для финального распространения; PCM16 оставлен для совместимости.");
    exportFormatLabel->setBuddy(exportFormatBox_);
    exportFormatRow->addWidget(exportFormatLabel);
    exportFormatRow->addWidget(exportFormatBox_, 1);
    exportCardLayout->addLayout(exportFormatRow);
    QObject::connect(exportFormatBox_, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, [this](int) {
            const bool integerPcm = exportFormatBox_->currentData().toInt() !=
                static_cast<int>(ventu::WavSampleFormat::Float32);
            tpdfDitherCheck_->setEnabled(integerPcm);
        });
    tpdfDitherCheck_->setEnabled(false);
    auto* tonalExportHint = new QLabel("Float32 — рабочий формат без потери запаса по уровню; PCM24 — готовый 24-битный мастер; PCM16 — старые устройства и совместимость. Метки тональности и лада попадут в имена WAV и manifest.");
    tonalExportHint->setObjectName("mutedText");
    tonalExportHint->setWordWrap(true);
    exportCardLayout->addWidget(tonalExportHint);
    auto* reworkHint = new QLabel("COMPOSITION REWORK · цельный музыкальный фрагмент на 4 / 8 / 16 тактов: гармония, мотив, бас, ударные, развитие секций и отдельные WAV-стемы. Исходный WAV можно переработать через Chop/Reorder.");
    reworkHint->setObjectName("mutedText");
    reworkHint->setWordWrap(true);
    exportCardLayout->addWidget(reworkHint);
    auto* actionRow = new QHBoxLayout();
    responsiveExportActionsLayout_ = actionRow;
    generateButton_ = new ventu::ui_materials::MaterialButton("СОЗДАТЬ НАБОР СЭМПЛОВ");
    generateButton_->setObjectName("primaryButton");
    generateButton_->setMinimumHeight(48);
    cancelButton_ = new ventu::ui_materials::MaterialButton("Отменить");
    cancelButton_->setEnabled(false);
    cancelButton_->setAccessibleName("Отменить текущую генерацию");
    openFolderButton_ = new ventu::ui_materials::MaterialButton("Открыть папку");
    openFolderButton_->setEnabled(false);
    actionRow->addWidget(cancelButton_);
    actionRow->addWidget(openFolderButton_);
    exportCardLayout->addLayout(actionRow);
    progress_ = new QProgressBar();
    progress_->setRange(0, 100);
    progress_->setValue(0);
    progress_->setTextVisible(false);
    progress_->setAccessibleName("Ход генерации аудиопака");
    progress_->setAccessibleDescription("Показывает число завершённых WAV-экспортов относительно запланированного количества.");
    progress_->setFixedHeight(8);
    exportCardLayout->addWidget(progress_);
    statusLabel_ = new QLabel("Готов к генерации · локальная обработка · без сетевых запросов");
    statusLabel_->setAccessibleName("Состояние генератора");
    statusLabel_->setObjectName("mutedText");
    exportCardLayout->addWidget(statusLabel_);
    renderLayout->addWidget(makeCard("06  /  ЭКСПОРТ И РЕЗУЛЬТАТ", exportCardLayout));
    renderLayout->addStretch(1);
    generatorPages->addTab(setupPage, QStringLiteral("01  PROFILE"));
    generatorPages->addTab(rhythmPage, QStringLiteral("02  RHYTHM"));
    generatorPages->addTab(processingPage, QStringLiteral("03  PROCESS"));
    generatorPages->addTab(sourcePage, QStringLiteral("04  CHOP / SOURCE"));
    generatorPages->addTab(renderPage, QStringLiteral("05  RENDER / PRINT"));
    generatorPages->tabBar()->hide();
    studioLayout->addWidget(generatorPages, 1);

    summaryLabel_ = new QLabel("Generated WAV files will appear here after the first render.");
    summaryLabel_->setObjectName("mutedText");
    filesList_ = new QListWidget();
    filesList_->setAccessibleName("Созданные аудиофайлы");
    log_ = new QPlainTextEdit();
    log_->setAccessibleName("Журнал генерации и диагностики");
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(1000);
    log_->setPlaceholderText("Generation activity and diagnostics…");

    auto* studioShell = new QWidget();
    studioShell->setObjectName(QStringLiteral("ventuStudioShell"));
    auto* shellLayout = new QVBoxLayout(studioShell);
    shellLayout->setContentsMargins(6, 6, 6, 6);
    shellLayout->setSpacing(8);

    auto* workspaceNav = new QTabBar(studioShell);
    workspaceNav->setObjectName(QStringLiteral("studioWorkspaceNav"));
    workspaceNav->setDrawBase(false);
    workspaceNav->setExpanding(true);
    workspaceNav->setUsesScrollButtons(true);
    workspaceNav->addTab(QStringLiteral("PROFILE  /  SOUND"));
    workspaceNav->addTab(QStringLiteral("RHYTHM  /  GROOVE"));
    workspaceNav->addTab(QStringLiteral("PROCESS  /  FX"));
    workspaceNav->addTab(QStringLiteral("CHOP  /  SOURCE"));
    workspaceNav->addTab(QStringLiteral("RENDER  /  PRINT"));
    workspaceNav->setCurrentIndex(0);
    connect(workspaceNav, &QTabBar::currentChanged, generatorPages,
            &QTabWidget::setCurrentIndex);
    shellLayout->addWidget(workspaceNav);

    auto* workColumns = new QHBoxLayout();
    workColumns->setSpacing(9);

    auto* leftPanel = new QFrame(studioShell);
    leftPanel->setObjectName(QStringLiteral("studioSidePanel"));
    leftPanel->setMinimumWidth(286);
    leftPanel->setMaximumWidth(350);
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(10, 10, 10, 10);
    leftLayout->setSpacing(8);

    auto* promptTitle = new QLabel(QStringLiteral("NEURAL PROMPT & TIMBRE LAB"), leftPanel);
    promptTitle->setObjectName(QStringLiteral("studioPanelTitle"));
    auto* prompt = new QPlainTextEdit(leftPanel);
    prompt->setObjectName(QStringLiteral("studioPrompt"));
    prompt->setAccessibleName(QStringLiteral("Creative sound brief"));
    prompt->setPlaceholderText(QStringLiteral(
        "Describe the sound direction, texture, atmosphere and rhythmic character…"));
    prompt->setPlainText(QStringLiteral(
        "Deep East Coast boom trap with soulful chops, warm tape texture, gritty drums and cinematic strings."));
    prompt->setMaximumHeight(94);
    prompt->setToolTip(QStringLiteral(
        "Creative brief for the session. The deterministic render is controlled by the explicit parameters in the workspaces."));
    auto* promptNote = new QLabel(QStringLiteral(
        "CREATIVE BRIEF  ·  RENDER PARAMETERS REMAIN EXPLICIT"), leftPanel);
    promptNote->setObjectName(QStringLiteral("studioEyebrow"));
    promptNote->setWordWrap(true);
    leftLayout->addWidget(promptTitle);
    leftLayout->addWidget(prompt);
    leftLayout->addWidget(promptNote);

    auto* settingsScroll = new QScrollArea(leftPanel);
    settingsScroll->setObjectName(QStringLiteral("studioSettingsScroll"));
    settingsScroll->setWidgetResizable(true);
    settingsScroll->setFrameShape(QFrame::NoFrame);
    settingsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    settingsScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    settingsScroll->setWidget(studio);
    leftLayout->addWidget(settingsScroll, 1);
    generateButton_->setMinimumHeight(52);
    leftLayout->addWidget(generateButton_);
    workColumns->addWidget(leftPanel, 3);

    auto* centerPanel = new QFrame(studioShell);
    centerPanel->setObjectName(QStringLiteral("studioCenterPanel"));
    auto* centerLayout = new QVBoxLayout(centerPanel);
    centerLayout->setContentsMargins(10, 10, 10, 10);
    centerLayout->setSpacing(8);

    auto* arrangementHeader = new QHBoxLayout();
    auto* arrangementTitle = new QLabel(QStringLiteral("ARRANGEMENT / MULTI-TRACK"), centerPanel);
    arrangementTitle->setObjectName(QStringLiteral("studioPanelTitle"));
    auto* arrangementMeta = new QLabel(QStringLiteral("ARRANGEMENT PREVIEW  ·  4 BAR GRID"), centerPanel);
    arrangementMeta->setObjectName(QStringLiteral("studioEyebrow"));
    arrangementHeader->addWidget(arrangementTitle);
    arrangementHeader->addStretch(1);
    arrangementHeader->addWidget(arrangementMeta);
    centerLayout->addLayout(arrangementHeader);
    auto* timeline = new StudioTimelinePreview(centerPanel);
    centerLayout->addWidget(timeline, 5);

    auto* spectrumHeader = new QHBoxLayout();
    auto* spectrumTitle = new QLabel(QStringLiteral("SPECTRAL WAVEFORM & GRAIN MORPHER"), centerPanel);
    spectrumTitle->setObjectName(QStringLiteral("studioPanelTitle"));
    auto* spectrumMeta = new QLabel(QStringLiteral("VISUAL FIELD  ·  PROFILE PREVIEW"), centerPanel);
    spectrumMeta->setObjectName(QStringLiteral("studioEyebrow"));
    spectrumHeader->addWidget(spectrumTitle);
    spectrumHeader->addStretch(1);
    spectrumHeader->addWidget(spectrumMeta);
    centerLayout->addLayout(spectrumHeader);
    auto* spectrum = new StudioSpectrumPreview(centerPanel);
    centerLayout->addWidget(spectrum, 4);

    auto* centerActions = new QHBoxLayout();
    auto* openDawButton = new ventu::ui_materials::MaterialButton(
        QStringLiteral("OPEN LIVE DAW"), centerPanel);
    auto* previewLatestButton = new ventu::ui_materials::MaterialButton(
        QStringLiteral("OPEN SELECTED SAMPLE"), centerPanel);
    auto* centerStatus = new QLabel(QStringLiteral(
        "VISUAL PROFILE PREVIEW  ·  OPEN LIVE DAW FOR EDITABLE AUDIO"), centerPanel);
    centerStatus->setObjectName(QStringLiteral("studioEyebrow"));
    centerActions->addWidget(openDawButton);
    centerActions->addWidget(previewLatestButton);
    centerActions->addStretch(1);
    centerActions->addWidget(centerStatus);
    centerLayout->addLayout(centerActions);
    connect(openDawButton, &QPushButton::clicked, this, [this] {
        if (tabs_ && dawTabIndex_ >= 0) tabs_->setCurrentIndex(dawTabIndex_);
    });
    connect(previewLatestButton, &QPushButton::clicked, this, [this] {
        const auto* item = filesList_ ? filesList_->currentItem() : nullptr;
        if (!item) return;
        const QString path = item->data(Qt::UserRole).toString();
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    previewLatestButton->setEnabled(false);
    connect(filesList_, &QListWidget::currentRowChanged, previewLatestButton,
            [previewLatestButton, this](int row) {
                previewLatestButton->setEnabled(row >= 0 && filesList_ && filesList_->count() > 0);
            });
    workColumns->addWidget(centerPanel, 6);

    auto* rightPanel = new QFrame(studioShell);
    rightPanel->setObjectName(QStringLiteral("studioSidePanel"));
    rightPanel->setMinimumWidth(260);
    rightPanel->setMaximumWidth(330);
    auto* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(10, 10, 10, 10);
    rightLayout->setSpacing(7);
    auto* libraryTitle = new QLabel(QStringLiteral("SAMPLE LIBRARY & GENERATION HISTORY"), rightPanel);
    libraryTitle->setObjectName(QStringLiteral("studioPanelTitle"));
    auto* librarySearch = new QLineEdit(rightPanel);
    librarySearch->setObjectName(QStringLiteral("studioLibrarySearch"));
    librarySearch->setPlaceholderText(QStringLiteral("Search samples, tags, categories…"));
    librarySearch->setClearButtonEnabled(true);
    auto* categoryTags = new QLabel(QStringLiteral("#drums   #bass   #chop   #vocal   #texture   #fx"), rightPanel);
    categoryTags->setObjectName(QStringLiteral("studioTagStrip"));
    categoryTags->setWordWrap(true);
    summaryLabel_->setWordWrap(true);
    summaryLabel_->setMaximumHeight(62);
    filesList_->setObjectName(QStringLiteral("studioSampleLibrary"));
    filesList_->setAlternatingRowColors(true);
    filesList_->setUniformItemSizes(true);
    filesList_->setMinimumHeight(140);
    auto* historyTitle = new QLabel(QStringLiteral("GENERATION HISTORY"), rightPanel);
    historyTitle->setObjectName(QStringLiteral("studioPanelTitle"));
    log_->setObjectName(QStringLiteral("studioHistoryLog"));
    log_->setMaximumHeight(180);
    log_->setMinimumHeight(105);
    rightLayout->addWidget(libraryTitle);
    rightLayout->addWidget(librarySearch);
    rightLayout->addWidget(categoryTags);
    rightLayout->addWidget(summaryLabel_);
    rightLayout->addWidget(filesList_, 1);
    rightLayout->addWidget(historyTitle);
    rightLayout->addWidget(log_);
    connect(librarySearch, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (!filesList_) return;
        const QString query = text.trimmed();
        for (int index = 0; index < filesList_->count(); ++index) {
            auto* item = filesList_->item(index);
            item->setHidden(!query.isEmpty()
                && !item->text().contains(query, Qt::CaseInsensitive));
        }
    });
    workColumns->addWidget(rightPanel, 3);
    shellLayout->addLayout(workColumns, 1);
    tabs->addTab(studioShell, QStringLiteral("VENTU STUDIO"));

    header->addWidget(bpmSpin_, 0, Qt::AlignVCenter);
    auto* timeSignature = new QLabel(QStringLiteral("4 / 4"), central);
    timeSignature->setObjectName(QStringLiteral("studioTransportChip"));
    timeSignature->setAlignment(Qt::AlignCenter);
    header->addWidget(timeSignature, 0, Qt::AlignVCenter);
    auto* previewTransport = new ventu::ui_materials::MaterialButton(
        QStringLiteral("OPEN SAMPLE"), central);
    previewTransport->setToolTip(QStringLiteral("Open the selected generated WAV in the system audio player."));
    previewTransport->setEnabled(false);
    header->addWidget(previewTransport, 0, Qt::AlignVCenter);
    connect(previewTransport, &QPushButton::clicked, this, [this] {
        const auto* item = filesList_ ? filesList_->currentItem() : nullptr;
        if (!item) return;
        const QString path = item->data(Qt::UserRole).toString();
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    connect(filesList_, &QListWidget::currentRowChanged, previewTransport,
            [previewTransport, this](int row) {
                previewTransport->setEnabled(row >= 0 && filesList_ && filesList_->count() > 0);
            });
    tabs_ = tabs;
#ifdef VENTU_HAS_DAW_STUDIO
    dawTabIndex_ = tabs->addTab(new ventu::daw::DawStudioWidget(tabs), "Ventu DAW");
#endif
    workstationTabIndex_ = tabs->addTab(
        new AudioWorkstationDialog(tabs), "Плагины · 332");
    tabs->setTabToolTip(workstationTabIndex_,
        "Quantum Audio 133 · Audio Suite 66 · Live Humanizer 133");

    connect(filesList_, &QListWidget::itemDoubleClicked, this, [](QListWidgetItem* item) {
        const QString path = item->data(Qt::UserRole).toString();
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });

    auto* about = new QWidget();
    auto* aboutLayout = new QVBoxLayout(about);
    auto* aboutText = new QLabel(
        "<h2>VentuSample — локальная звуковая рабочая станция</h2>"
        "<p>Процедурный генератор хип-хоп-сэмплов с воспроизводимыми seed-вариациями."
        " Все вычисления выполняются локально; pack по умолчанию печатается в PCM24 с True-Peak-нормализацией.</p>"
        "<h3>Профили</h3><p>Boom Bap · East Coast · Harlem Dip-Trap · G-Unit · Modern Trap · Atlanta Trap · UK Drill · UK Grime · Memphis · Jazz Rap · G-Funk · Boom Trap · Cripple Trill.</p>"
        "<h3>Что генерируется</h3><p>Полные лупы, мелодии, ударные, басовые партии, наборы одиночных сэмплов и Composition Rework — цельные музыкальные фрагменты с гармонией, мотивом, басом, барабанами, секционной динамикой и отдельными стемами."
        " Каждая вариация получает независимый детерминированный seed.</p>"
        "<h3>Инженерные ограничения</h3><p>Офлайн-рендеринг; фиксированные диапазоны параметров; ограничение длительности и числа вариантов;"
        " отсутствие скрытой загрузки библиотек, сетевого телеметрирования и обращения к устройствам записи.</p>"
        "<p>0.1.0 · Windows / Linux / macOS (Qt 6 desktop target)</p>"
        "<p><b>Разработчик:</b> Ivan-VHS</p>");
    aboutText->setWordWrap(true);
    aboutLayout->addWidget(aboutText);
    aboutLayout->addStretch();
    auto* aboutScroll = new QScrollArea();
    aboutScroll->setWidgetResizable(true);
    aboutScroll->setFrameShape(QFrame::NoFrame);
    aboutScroll->setWidget(about);
    tabs->addTab(aboutScroll, "О приложении");
    tabs->tabBar()->hide();

    tabs_ = tabs;

    auto* inspector = new QFrame(central);
    inspectorPanel_ = inspector;
    inspector->setObjectName("shellInspector");
    inspector->setMinimumWidth(190);
    inspector->setMaximumWidth(250);
    auto* inspectorLayout = new QVBoxLayout(inspector);
    inspectorLayout->setContentsMargins(10, 8, 10, 8);
    inspectorLayout->setSpacing(5);
    auto* inspectorTitle = new QLabel("ИНСПЕКТОР");
    inspectorTitle->setObjectName("fieldLabel");
    inspectorLayout->addWidget(inspectorTitle);
    const auto addInspectorField = [inspectorLayout](const QString& label, QLabel** value) {
        auto* caption = new QLabel(label);
        caption->setObjectName("mutedText");
        *value = new QLabel("—");
        (*value)->setObjectName("inspectorValue");
        (*value)->setWordWrap(true);
        (*value)->setTextInteractionFlags(Qt::TextSelectableByMouse);
        inspectorLayout->addSpacing(6);
        inspectorLayout->addWidget(caption);
        inspectorLayout->addWidget(*value);
    };
    addInspectorField("ЖАНРОВЫЙ ПРОФИЛЬ", &inspectorStyle_);
    addInspectorField("ТИП РЕЗУЛЬТАТА", &inspectorTarget_);
    addInspectorField("ТЕМП И ДЛИНА", &inspectorTempo_);
    addInspectorField("ФОРМАТ РЕНДЕРА", &inspectorFormat_);
    addInspectorField("ПАПКА ЭКСПОРТА", &inspectorOutput_);
    inspectorLayout->addStretch();
    auto* safetyHint = new QLabel("РЕНДЕРИНГ\nЛОКАЛЬНО\nБЕЗ СЕТИ И AUDIO DEVICE I/O");
    safetyHint->setObjectName("mutedText");
    safetyHint->setWordWrap(true);
    inspectorLayout->addWidget(safetyHint);

    auto* shellSplitter = new QSplitter(Qt::Horizontal, central);
    workspaceSplitter_ = shellSplitter;
    shellSplitter->setObjectName("moraWorkspaceSplitter");
    shellSplitter->setHandleWidth(3);
    shellSplitter->addWidget(tabs_);
    shellSplitter->addWidget(inspector);
    shellSplitter->setStretchFactor(0, 1);
    shellSplitter->setStretchFactor(1, 0);
    shellSplitter->setCollapsible(0, false);
    shellSplitter->setCollapsible(1, true);
    shellSplitter->setSizes({1300, 230});
    root->addWidget(shellSplitter, 1);
    setCentralWidget(central);
    auto* footer = statusBar();
    footer->setObjectName(QStringLiteral("studioFooter"));
    footer->setSizeGripEnabled(false);
    footer->showMessage(QStringLiteral(
        "●  VENTUSAMPLE STUDIO 4.0     LOCAL RENDER     PCM16 WAV     DETERMINISTIC SESSION"));

    const auto updateWorkspaceDensity = [this, inspector, shellSplitter](int index) {
        const bool focused = index == 0
            || index == workstationTabIndex_
#ifdef VENTU_HAS_DAW_STUDIO
            || index == dawTabIndex_
#endif
            ;
        inspector->setVisible(!focused);
        shellSplitter->setSizes(focused ? QList<int>{1, 0}
                                        : QList<int>{1300, 230});
    };
    connect(tabs_, &QTabWidget::currentChanged, this, [this, updateWorkspaceDensity](int index) {
        updateWorkspaceDensity(index);
        refreshWorkspaceInspector();
    });
    updateResponsiveLayout();
    const auto refreshInspector = [this] { refreshWorkspaceInspector(); };
    connect(styleBox_, &QComboBox::currentTextChanged, this, refreshInspector);
    connect(targetBox_, &QComboBox::currentTextChanged, this, refreshInspector);
    connect(rateBox_, &QComboBox::currentTextChanged, this, refreshInspector);
    connect(bpmSpin_, qOverload<int>(&QSpinBox::valueChanged), this, refreshInspector);
    connect(barsSpin_, qOverload<int>(&QSpinBox::valueChanged), this, refreshInspector);
    connect(outputPath_, &QLineEdit::textChanged, this, refreshInspector);
    refreshWorkspaceInspector();

    connect(saveProfileButton, &QPushButton::clicked, this, &MainWindow::savePreset);
    connect(loadProfileButton, &QPushButton::clicked, this, &MainWindow::loadPreset);
    connect(pluginsButton, &QPushButton::clicked, this, [this] {
        if (tabs_ && workstationTabIndex_ >= 0)
            tabs_->setCurrentIndex(workstationTabIndex_);
    });
    connect(motionButton, &QPushButton::clicked, this, &MainWindow::showMotionSettings);
    connect(browseButton, &QPushButton::clicked, this, [this] {
        const QString initial = outputPath_->text().isEmpty()
            ? QStandardPaths::writableLocation(QStandardPaths::MusicLocation) : outputPath_->text();
        const QString directory = QFileDialog::getExistingDirectory(this, "Папка экспорта", initial);
        if (!directory.isEmpty()) outputPath_->setText(directory);
    });
    connect(sourceBrowseButton_, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, "Выбрать исходный WAV",
            QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
            "WAV audio (*.wav *.WAV)");
        if (!path.isEmpty()) sourceSamplePath_->setText(path);
    });
    connect(proceduralBrowse, &QPushButton::clicked, this, [this] {
        const QString initial = proceduralInstrumentPath_->text().isEmpty()
            ? QDir::currentPath() : QFileInfo(proceduralInstrumentPath_->text()).absolutePath();
        const QString path = QFileDialog::getOpenFileName(this, "Выбрать процедурный инструмент",
            initial, "Ventu Instrument Recipe (*.vti)");
        if (!path.isEmpty()) proceduralInstrumentPath_->setText(path);
    });
    connect(sourceMixSlider_, &QSlider::valueChanged, this, [this](int value) {
        sourceMixValue_->setText(QString::number(value));
    });
    connect(sourceSamplePath_, &QLineEdit::textChanged, this, [this] {
        referenceProfile_.reset();
        applyReferenceButton_->setEnabled(false);
        referenceAnalysisLabel_->setText("Путь изменён — запусти анализ Music DNA заново.");
    });
    connect(referenceInfluenceSlider_, &QSlider::valueChanged, this, [this](int value) {
        referenceInfluenceValue_->setText(QString::number(value) + "%");
    });
    connect(analyzeReferenceButton_, &QPushButton::clicked, this, [this] {
        const QString path = sourceSamplePath_->text().trimmed();
        if (path.isEmpty()) {
            QMessageBox::information(this, "Music DNA", "Сначала выбери исходный WAV-файл.");
            return;
        }
        std::string error;
        const auto audio = ventu::loadWave(pathFromQString(path), error);
        if (!error.empty() || audio.samples.empty()) {
            QMessageBox::warning(this, "Music DNA — ошибка чтения",
                QString::fromUtf8(error.c_str()));
            return;
        }
        auto profile = ventu::analyzeMusicReference(audio);
        if (!profile.valid) {
            QMessageBox::warning(this, "Music DNA — анализ не выполнен",
                QString::fromUtf8(profile.error.c_str()));
            return;
        }
        referenceProfile_ = profile;
        const QString bpmText = profile.estimatedBpm > 0
            ? QString("%1 BPM · confidence %2%")
                .arg(profile.estimatedBpm)
                .arg(profile.bpmConfidence * 100.0, 0, 'f', 0)
            : QString("BPM не определён");
        const QString swingText = profile.swingDetected
            ? QString("swing %1%").arg(profile.estimatedSwingPercent)
            : QString("swing — недостаточно данных");
        referenceAnalysisLabel_->setText(
            QString("%1 · %2 · атаки %3/с · LOW %4 / MID %5 / HIGH %6 · stereo %7%")
                .arg(bpmText, swingText)
                .arg(profile.transientPerSecond, 0, 'f', 1)
                .arg(profile.lowBandPercent, 0, 'f', 0)
                .arg(profile.midBandPercent, 0, 'f', 0)
                .arg(profile.highBandPercent, 0, 'f', 0)
                .arg(profile.stereoWidthPercent, 0, 'f', 0));
        applyReferenceButton_->setEnabled(true);
        appendLog(QString("MUSIC DNA  %1 · %2 · %3 attacks/sec")
            .arg(QFileInfo(path).fileName(), bpmText, QString::number(profile.transientPerSecond, 'f', 1)));
        statusLabel_->setText("Music DNA проанализирован. Выбери силу влияния и примени профиль.");
    });
    connect(applyReferenceButton_, &QPushButton::clicked, this, [this] {
        if (!referenceProfile_) return;
        const auto current = parameters();
        const auto updated = ventu::applyMusicReference(
            *referenceProfile_, current, referenceInfluenceSlider_->value());
        applyParameters(updated);
        saveSettings();
        appendLog(QString("MUSIC DNA APPLIED  %1 BPM · swing %2% · density %3% · influence %4%")
            .arg(updated.bpm).arg(updated.swingPercent).arg(updated.densityPercent)
            .arg(referenceInfluenceSlider_->value()));
        statusLabel_->setText("Музыкальный профиль референса применён к генератору.");
    });
    connect(rateBox_, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        const int rate = text.toInt();
        const int maximum = std::min(20000, static_cast<int>(rate * 0.49));
        lpSlider_->setMaximum(maximum);
        if (lpSlider_->value() > maximum) lpSlider_->setValue(maximum);
    });
    connect(formatBox_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
        const bool integerPcm = index != static_cast<int>(ventu::WavSampleFormat::Float32);
        tpdfDitherCheck_->setEnabled(integerPcm);
        if (!integerPcm) tpdfDitherCheck_->setChecked(false);
    });
    connect(generateButton_, &QPushButton::clicked, this, &MainWindow::startGeneration);
    connect(cancelButton_, &QPushButton::clicked, this, [this] {
        if (!cancelButton_->isEnabled()) return;
        cancelRequested_.store(true, std::memory_order_relaxed);
        cancelButton_->setEnabled(false);
        statusLabel_->setText("Отмена запрошена · текущий файл завершится, затем пакет будет удалён.");
        appendLog("CANCEL REQUESTED  waiting for the current WAV export boundary");
    });
    connect(openFolderButton_, &QPushButton::clicked, this, [this] {
        const QString path = lastOutputDirectory_.isEmpty() ? outputPath_->text() : lastOutputDirectory_;
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    connect(themeBox_, qOverload<int>(&QComboBox::currentIndexChanged), this,
            [this](int) { applyTheme(); saveSettings(); });
    connect(swingSlider_, &QSlider::valueChanged, this, [this](int) { saveSettings(); });

    const auto bindShortcut = [this](const QKeySequence& sequence, const auto& action) {
        auto* shortcut = new QShortcut(sequence, this);
        shortcut->setContext(Qt::WindowShortcut);
        connect(shortcut, &QShortcut::activated, this, action);
    };
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Plus), [this] { adjustInterfaceFont(1); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Equal), [this] { adjustInterfaceFont(1); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Minus), [this] { adjustInterfaceFont(-1); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_0), [this] { resetInterfaceFont(); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma), [this] { showMotionSettings(); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_S), [this] { savePreset(); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_O), [this] { loadPreset(); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), [this] { showCommandPalette(); });
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), [this] {
        if (generateButton_ && generateButton_->isEnabled()) generateButton_->click();
    });
    for (int index = 0; index < 3; ++index) {
        bindShortcut(QKeySequence(QString("Ctrl+%1").arg(index + 1)), [this, index] {
            if (tabs_ && index < tabs_->count()) tabs_->setCurrentIndex(index);
        });
    }
}

void MainWindow::analyzeWavSource() {
    QString path = sourceSamplePath_ ? sourceSamplePath_->text().trimmed() : QString();
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        path = QFileDialog::getOpenFileName(
            this, "Mix Booth — выбрать исходный WAV",
            path.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::MusicLocation) : path,
            "PCM16 WAV (*.wav)");
    }
    if (path.isEmpty()) return;

    const QByteArray pathUtf8 = path.toUtf8();
    ventu_audio_buffer source{};
    const int loadStatus = ventu_audio_load_wav(pathUtf8.constData(), &source);
    if (loadStatus != 0) {
        QMessageBox::warning(
            this,
            "Mix Booth — не удалось прочитать WAV",
            QString("Файл не загружен (код %1).\n"
                    "Ожидается bounded PCM16 WAV mono/stereo, 8–192 kHz.")
                .arg(loadStatus));
        return;
    }

    ventusample_audio_buffer_view_v1 view{};
    view.samples = source.samples;
    view.frames = static_cast<uint64_t>(source.frames);
    view.sample_rate = static_cast<uint32_t>(source.sample_rate);
    view.channels = static_cast<uint32_t>(source.channels);

    ventusample_audio_analysis_v1 analysis{};
    const int32_t analysisStatus = ventusample_audio_analyze_v1(&view, &analysis);
    if (analysisStatus != VENTUSAMPLE_AUDIO_DSP_OK) {
        ventu_audio_free(&source);
        QMessageBox::warning(this, "Mix Booth", "Анализ сигнала отклонён проверкой входных данных.");
        return;
    }

    const auto number = [](double value, int decimals = 3) {
        return QString::number(value, 'f', decimals);
    };
    QString loudnessText = "Недоступен: для этого отчёта требуется 48 kHz.";
    if (source.sample_rate == VENTUSAMPLE_AUDIO_LOUDNESS_SAMPLE_RATE) {
        ventusample_audio_loudness_v1 loudness{};
        loudness.struct_size = static_cast<uint32_t>(sizeof(loudness));
        loudness.abi_version = VENTUSAMPLE_AUDIO_LOUDNESS_ABI_VERSION;
        if (ventusample_audio_loudness_analyze_v1(&view, &loudness) ==
            VENTUSAMPLE_AUDIO_LOUDNESS_OK) {
            if (loudness.integrated_valid != 0u) {
                loudnessText = number(loudness.integrated_lufs, 2) + " LUFS · integrated";
            } else {
                loudnessText = "Недостаточно материала или измеримое окно не прошло gating.";
            }
        } else {
            loudnessText = "LUFS-анализ отклонён проверкой входных данных.";
        }
    }

    QString stereoText = "mono / не применяется";
    if (source.channels == 2u) {
        stereoText = analysis.stereo_correlation_valid != 0
            ? number(analysis.stereo_correlation, 3)
            : "недостаточно коррелируемых данных";
    }

    const QString report =
        QString("Файл: %1\n"
                "Размер сигнала: %2 frames · %3 channels · %4 Hz\n\n"
                "Peak: %5 FS\n"
                "RMS: %6 FS\n"
                "Crest: %7 dB\n"
                "Над full scale: %8 samples\n"
                "DC L/R: %9 / %10\n"
                "Mid / Side RMS: %11 / %12\n"
                "Stereo correlation: %13\n"
                "Low / Mid / High band RMS: %14 / %15 / %16\n"
                "Integrated loudness: %17\n\n"
                "Анализ read-only. Исходный файл не изменён.")
            .arg(QFileInfo(path).fileName())
            .arg(static_cast<qulonglong>(analysis.frames))
            .arg(analysis.channels)
            .arg(analysis.sample_rate)
            .arg(number(analysis.peak))
            .arg(number(analysis.rms))
            .arg(number(analysis.crest_db, 2))
            .arg(static_cast<qulonglong>(analysis.over_full_scale_samples))
            .arg(number(analysis.left_dc_offset))
            .arg(number(analysis.right_dc_offset))
            .arg(number(analysis.mid_rms))
            .arg(number(analysis.side_rms))
            .arg(stereoText)
            .arg(number(analysis.low_band_rms))
            .arg(number(analysis.mid_band_rms))
            .arg(number(analysis.high_band_rms))
            .arg(loudnessText);

    if (sourceSamplePath_) sourceSamplePath_->setText(path);
    appendLog("Mix Booth analysis: " + QFileInfo(path).fileName());
    ventu_audio_free(&source);

    QMessageBox::information(this, "CRATE Studio — Mix Booth", report);
}

void MainWindow::exportMidi() {
    if (generateButton_ && !generateButton_->isEnabled()) {
        QMessageBox::information(this, "Экспорт MIDI",
            "Дождитесь завершения текущей генерации аудиопака.");
        return;
    }

    const QString filename = QFileDialog::getSaveFileName(
        this, "Экспортировать MIDI",
        QStandardPaths::writableLocation(QStandardPaths::MusicLocation)
            + QStringLiteral("/VentuSample.mid"),
        "Standard MIDI File (*.mid *.midi)");
    if (filename.isEmpty()) return;

    const ventu::Parameters current = parameters();
    if (const auto issue = ventu::validate(current); !issue.empty()) {
        QMessageBox::warning(this, "Параметры генератора", q(issue));
        return;
    }

    ventu::AudioBuffer audio;
    if (current.target != ventu::Target::OneShotKit)
        audio = ventu::render(current, 0);

    std::string error;
    if (!ventu::writeMidiFile(pathFromQString(filename), current, audio, error)) {
        statusLabel_->setText("Не удалось экспортировать MIDI");
        QMessageBox::warning(this, "Экспорт MIDI", q(error));
        return;
    }

    const QString message = "MIDI экспортирован: " + QFileInfo(filename).fileName();
    appendLog(message);
    statusLabel_->setText(message + " · 480 PPQ · 4 дорожки");
    QMessageBox::information(this, "Экспорт MIDI",
        message + "\nФайл содержит отдельные дорожки ударных, баса и мелодии.");
}

void MainWindow::showPlugins(const QString& selected) {
    QDialog dialog(this);
    dialog.setWindowTitle("VentuSample — менеджер плагинов");
    dialog.resize(fitLandscapeWindow(QSize(960, 540)));
    auto* root = new QVBoxLayout(&dialog);
    auto* intro = new QLabel("19 общих внутренних модулей · встроенный C++ host · версионированный Plugin API");
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto* searchRow = new QHBoxLayout();
    auto* searchLabel = new QLabel("Поиск модулей:", &dialog);
    auto* search = new QLineEdit(&dialog);
    search->setPlaceholderText("Название, ID, домен, описание или capability…");
    search->setAccessibleName("Поиск внутренних плагинов");
    search->setClearButtonEnabled(true);
    searchRow->addWidget(searchLabel);
    searchRow->addWidget(search, 1);
    root->addLayout(searchRow);
    auto* countLabel = new QLabel(&dialog);
    countLabel->setAccessibleName("Количество найденных модулей");
    root->addWidget(countLabel);

    auto* columns = new QHBoxLayout();
    auto* list = new QListWidget(&dialog);
    list->setAccessibleName("Список внутренних плагинов VentuSample");
    list->setAccessibleDescription("Выберите модуль, чтобы просмотреть его API, capabilities и состояние.");
    auto* details = new QPlainTextEdit(&dialog);
    details->setReadOnly(true);
    details->setAccessibleName("Подробности выбранного плагина");
    details->setAccessibleDescription("Версия, домен, источник, операция, capabilities и состояние обработчика.");
    details->setMinimumWidth(440);
    columns->addWidget(list, 1);
    columns->addWidget(details, 2);
    root->addLayout(columns, 1);

    auto* actions = new QHBoxLayout();
    auto* discover = new ventu::ui_materials::MaterialButton("Обнаружить расширения…", &dialog);
    auto* toggle = new ventu::ui_materials::MaterialButton("Включить / отключить", &dialog);
    auto* run = new ventu::ui_materials::MaterialButton("Запустить плагин", &dialog);
    auto* close = new ventu::ui_materials::MaterialButton("Закрыть", &dialog);
    actions->addWidget(discover);
    actions->addWidget(toggle);
    actions->addWidget(run);
    actions->addStretch();
    actions->addWidget(close);
    root->addLayout(actions);

    const auto refresh = [this, list, details, selected, search, countLabel] {
        const QString current = list->currentItem()
            ? list->currentItem()->data(Qt::UserRole).toString() : selected;
        const QString term = search->text().trimmed();
        list->clear();
        int selectedRow = 0;
        int row = 0;
        const auto plugins = pluginManager_.plugins();
        for (const auto& plugin : plugins) {
            QString searchable = QString::fromStdString(plugin.name) + " "
                + QString::fromStdString(plugin.id) + " "
                + QString::fromStdString(plugin.version) + " "
                + QString::fromStdString(plugin.domain) + " "
                + QString::fromStdString(plugin.source) + " "
                + QString::fromStdString(plugin.operation) + " "
                + QString::fromStdString(plugin.description);
            for (const auto& capability : plugin.capabilities)
                searchable += " " + QString::fromStdString(capability);
            if (!term.isEmpty()
                && !searchable.contains(term, Qt::CaseInsensitive)) {
                continue;
            }

            const bool enabled = pluginManager_.isEnabled(plugin.id);
            auto* item = new QListWidgetItem(
                QString::fromStdString(plugin.name) + (enabled ? "   [ВКЛ]" : "   [ВЫКЛ]"), list);
            item->setData(Qt::UserRole, QString::fromStdString(plugin.id));
            if (QString::fromStdString(plugin.id) == current) selectedRow = row;
            ++row;
        }
        if (list->count() > 0) {
            list->setCurrentRow(selectedRow);
        } else {
            details->setPlainText(term.isEmpty()
                ? "Нет зарегистрированных модулей."
                : "По запросу ничего не найдено. Измените поисковую строку или очистите фильтр.");
        }
        countLabel->setText(
            QString("%1 из %2 модулей").arg(list->count()).arg(plugins.size()));
    };
    const auto updateDetails = [this, list, details, toggle, run] {
        const auto* item = list->currentItem();
        if (!item) {
            details->clear();
            toggle->setEnabled(false);
            run->setEnabled(false);
            return;
        }
        const auto id = item->data(Qt::UserRole).toString().toStdString();
        const auto* plugin = pluginManager_.find(id);
        if (!plugin) return;
        const auto statuses = pluginManager_.statuses();
        const auto status = std::find_if(statuses.begin(), statuses.end(),
            [&id](const ventu::PluginStatus& value) { return value.descriptor.id == id; });
        const bool hasHandler = status != statuses.end() && status->handlerAttached;
        const bool enabled = pluginManager_.isEnabled(id);
        QString text = QString("NAME: %1\nID: %2\nVERSION: %3\nAPI: %4\nDOMAIN: %5\nSOURCE: %6\nOPERATION: %7\n\n%8\n\nCAPABILITIES:\n")
            .arg(QString::fromStdString(plugin->name),
                 QString::fromStdString(plugin->id),
                 QString::fromStdString(plugin->version),
                 QString::number(plugin->apiVersion),
                 QString::fromStdString(plugin->domain),
                 QString::fromStdString(plugin->source),
                 QString::fromStdString(plugin->operation),
                 QString::fromStdString(plugin->description));
        for (const auto& capability : plugin->capabilities)
            text += " • " + QString::fromStdString(capability) + "\n";
        text += QString("\nSTATUS: %1\nHANDLER: %2\nMANIFEST: %3")
            .arg(enabled ? "ENABLED" : "DISABLED",
                 hasHandler ? "ATTACHED" : "NOT ATTACHED",
                 QString::fromStdString(plugin->manifestPath));
        if (status != statuses.end() && !status->lastError.empty())
            text += "\nLAST ERROR: " + QString::fromStdString(status->lastError);
        details->setPlainText(text);
        toggle->setEnabled(hasHandler || enabled);
        toggle->setText(enabled ? "Отключить" : "Включить");
        run->setEnabled(enabled && hasHandler);
    };

    refresh();
    connect(discover, &QPushButton::clicked, &dialog, [this, &dialog, details, refresh, updateDetails] {
        const QString directory = QFileDialog::getExistingDirectory(
            &dialog, "Каталог расширений", QCoreApplication::applicationDirPath());
        if (directory.isEmpty()) return;
        std::vector<std::string> diagnostics;
        const auto count = pluginManager_.discoverManifests(pathFromQString(directory), &diagnostics);
        QString report = QString("Обнаружено новых манифестов: %1").arg(static_cast<qulonglong>(count));
        for (const auto& item : diagnostics)
            report += "\n• " + QString::fromStdString(item);
        details->setPlainText(report);
        refresh();
        updateDetails();
    });
    connect(list, &QListWidget::currentRowChanged, &dialog, [updateDetails](int) { updateDetails(); });
    connect(toggle, &QPushButton::clicked, &dialog, [this, list, refresh, updateDetails] {
        const auto* item = list->currentItem();
        if (!item) return;
        const auto id = item->data(Qt::UserRole).toString().toStdString();
        pluginManager_.setEnabled(id, !pluginManager_.isEnabled(id));
        saveSettings();
        refresh();
        updateDetails();
    });
    connect(run, &QPushButton::clicked, &dialog, [this, list, details, updateDetails] {
        const auto* item = list->currentItem();
        if (!item) return;
        const auto id = item->data(Qt::UserRole).toString().toStdString();
        ventu::PluginContext context;
        context.parameters = parameters();
        context.workspaceRoot = pathFromQString(QCoreApplication::applicationDirPath());
        context.outputDirectory = pathFromQString(outputPath_->text());
        const auto result = pluginManager_.execute(id, context);
        QString report = QString::fromStdString(result.summary);
        for (const auto& detail : result.details)
            report += "\n• " + QString::fromStdString(detail);
        details->setPlainText(report);
        appendLog(QString("PLUGIN %1  %2").arg(QString::fromStdString(id),
                                               result.success ? "OK" : "FAILED"));
    });
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(search, &QLineEdit::textChanged, &dialog, [refresh, updateDetails] {
        refresh();
        updateDetails();
    });
    auto* findShortcut = new QShortcut(QKeySequence::Find, &dialog);
    connect(findShortcut, &QShortcut::activated, &dialog, [search] {
        search->setFocus();
        search->selectAll();
    });
    updateDetails();
    ventu::ui_ux::applyAccessibleDefaults(&dialog);
    dialog.exec();
}


void MainWindow::showCommandPalette() {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("VentuSample · Командная палитра"));
        dialog.setModal(true);
        dialog.resize(fitLandscapeWindow(QSize(720, 405)));
        auto* layout = new QVBoxLayout(&dialog);
        auto* heading = new QLabel(QStringLiteral("БЫСТРЫЕ ДЕЙСТВИЯ"), &dialog);
        heading->setObjectName(QStringLiteral("paletteBadge"));
        auto* search = new QLineEdit(&dialog);
        search->setPlaceholderText(QStringLiteral("Найти команду: пресет, MIDI, генерация, тема…"));
        search->setClearButtonEnabled(true);
        auto* results = new QListWidget(&dialog);
        results->setAccessibleName(QStringLiteral("Доступные команды VentuSample"));
        results->setUniformItemSizes(true);
        auto* hint = new QLabel(QStringLiteral("Enter — выполнить · Esc — закрыть · Ctrl+K — открыть"), &dialog);
        hint->setObjectName(QStringLiteral("mutedText"));
        layout->addWidget(heading);
        layout->addWidget(search);
        layout->addWidget(results, 1);
        layout->addWidget(hint);

        QList<QAction*> commands;
        std::function<void(const QList<QAction*>&)> collectActions;
        collectActions = [&commands, &collectActions](const QList<QAction*>& actions) {
            for (QAction* action : actions) {
                if (!action || action->isSeparator() || !action->isEnabled()) continue;
                if (action->menu()) {
                    collectActions(action->menu()->actions());
                } else if (!action->text().trimmed().isEmpty()) {
                    commands.push_back(action);
                }
            }
        };
        for (QAction* topLevel : menuBar()->actions()) {
            if (topLevel && topLevel->menu()) collectActions(topLevel->menu()->actions());
        }

        QList<QAction*> visible;
        const auto refresh = [&] {
            visible.clear();
            results->clear();
            const QString query = search->text().simplified().toCaseFolded();
            for (QAction* action : commands) {
                QString label = action->text();
                label.remove(QLatin1Char('&'));
                const QString searchable = (label + QLatin1Char(' ') + action->toolTip()
                    + QLatin1Char(' ') + action->statusTip()).toCaseFolded();
                if (!query.isEmpty() && !searchable.contains(query)) continue;
                visible.push_back(action);
                results->addItem(label);
            }
            if (results->count() > 0) results->setCurrentRow(0);
        };
        const auto executeSelected = [&] {
            const int row = results->currentRow();
            if (row < 0 || row >= visible.size()) return;
            QAction* selected = visible.at(row);
            dialog.accept();
            if (selected && selected->isEnabled()) selected->trigger();
        };
        connect(search, &QLineEdit::textChanged, &dialog, refresh);
        connect(search, &QLineEdit::returnPressed, &dialog, executeSelected);
        connect(results, &QListWidget::itemActivated, &dialog,
                [&executeSelected](QListWidgetItem*) { executeSelected(); });
        refresh();
        search->setFocus();
        dialog.exec();
}


void MainWindow::loadSettings() {
    QSettings settings;
    settings.beginGroup("generator");
    setCombo(styleBox_, settings.value("style", "East Coast").toString());
    setCombo(targetBox_, settings.value("target", "Полный луп").toString());
    setCombo(keyBox_, settings.value("key", "C").toString());
    setCombo(scaleBox_, settings.value("scale", "Natural Minor").toString());
    setCombo(samplerBox_, settings.value("sampler", "MPC 3000XL").toString());
    setCombo(timbreBox_, settings.value("timbre", "Keys").toString());
    setCombo(rateBox_, settings.value("rate", "44100").toString());
    const int savedExportFormat = settings.value(
        "export_format", static_cast<int>(ventu::WavSampleFormat::Float32)).toInt();
    const int savedExportIndex = exportFormatBox_->findData(savedExportFormat);
    exportFormatBox_->setCurrentIndex(savedExportIndex >= 0
        ? savedExportIndex : exportFormatBox_->findData(
            static_cast<int>(ventu::WavSampleFormat::Float32)));
    bpmSpin_->setValue(settings.value("bpm", 93).toInt());
    barsSpin_->setValue(settings.value("bars", 4).toInt());
    variationsSpin_->setValue(settings.value("variations", 8).toInt());
    seedSpin_->setValue(settings.value("seed", 2500).toInt());
    snareOffsetSpin_->setValue(settings.value("snare_offset", 15).toInt());
    ratioSpin_->setValue(settings.value("ratio", 4.0).toDouble());
    swingSlider_->setValue(settings.value("swing", 58).toInt());
    densitySlider_->setValue(settings.value("density", 64).toInt());
    gritSlider_->setValue(settings.value("grit", 22).toInt());
    saturationSlider_->setValue(settings.value("saturation", 24).toInt());
    stereoSlider_->setValue(settings.value("stereo", 72).toInt());
    hpSlider_->setValue(settings.value("hp", 32).toInt());
    lpSlider_->setValue(settings.value("lp", 18000).toInt());
    tripletCheck_->setChecked(settings.value("triplets", true).toBool());
    humanizeCheck_->setChecked(settings.value("humanize", true).toBool());
    dustCheck_->setChecked(settings.value("dust", false).toBool());
    stochasticCheck_->setChecked(settings.value("stochastic_enabled", false).toBool());
    exportFormatBox_->setCurrentIndex(std::clamp(
        exportFormatBox_->findData(settings.value("export_format", static_cast<int>(ventu::WavSampleFormat::Float32)).toInt()), 0, 2));
    const bool integerPcmExport = exportFormatBox_->currentData().toInt()
        != static_cast<int>(ventu::WavSampleFormat::Float32);
    tpdfDitherCheck_->setEnabled(integerPcmExport);
    tpdfDitherCheck_->setChecked(integerPcmExport
        && settings.value("tpdf_dither", true).toBool());
    midiExportCheck_->setChecked(settings.value("export_midi", false).toBool());
    normalizePeakCheck_->setChecked(settings.value("normalize_peak", true).toBool());
    targetPeakSpin_->setValue(settings.value("target_peak_dbfs", -1.0).toDouble());
    masteringCheck_->setChecked(settings.value("mastering_enabled", true).toBool());
    livingEnhancementCheck_->setChecked(settings.value("living_enhancement_enabled", true).toBool());
    exportFormatBox_->setCurrentIndex(std::clamp(settings.value("export_format", 1).toInt(), 0, 2));
    stochasticIntensitySlider_->setValue(settings.value("stochastic_intensity", 45).toInt());
    stochasticTriggerBox_->setCurrentIndex(std::clamp(settings.value("stochastic_trigger", 0).toInt(), 0, 2));
    const auto poolMask = static_cast<unsigned int>(settings.value("stochastic_pool_mask", 255).toUInt());
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect)
        stochasticPoolChecks_[effect]->setChecked((poolMask & (1u << effect)) != 0u);
    stochasticTopologyBox_->setCurrentIndex(std::clamp(settings.value("stochastic_topology", 0).toInt(), 0, 2));
    {
        const QSignalBlocker themeLoadGuard(themeBox_);
        const QString savedTheme = settings.value("theme").toString().trimmed().toLower();
        // Legacy "mora"/Amber preferences resolve to the canonical dark preset.
        const QString canonicalTheme = savedTheme == "moss"
            ? QStringLiteral("moss")
            : savedTheme == "light"
                ? QStringLiteral("light")
                : savedTheme == "lobster"
                    ? QStringLiteral("lobster")
                    : savedTheme == "imperial"
                        ? QStringLiteral("imperial")
                        : QStringLiteral("studio");
        themeBox_->setCurrentIndex(themeBox_->findData(canonicalTheme));
    }
    outputPath_->setText(settings.value("output", QStandardPaths::writableLocation(QStandardPaths::MusicLocation) + "/VentuSample").toString());
    sourceSamplePath_->setText(settings.value("source_sample", "").toString());
    proceduralInstrumentPath_->setText(settings.value("procedural_instrument", "").toString());
    sourceMixSlider_->setValue(settings.value("source_mix", 65).toInt());
    sourcePitchSpin_->setValue(settings.value("source_pitch", 0).toInt());
    const int chopSteps = settings.value("source_chop_steps", 4).toInt();
    sourceChopGridBox_->setCurrentIndex(chopSteps == 8 ? 1 : chopSteps == 16 ? 2 : chopSteps == 32 ? 3 : 0);
    referenceInfluenceSlider_->setValue(settings.value("reference_influence", 75).toInt());
    settings.endGroup();
    settings.beginGroup("ui_motion");
    motionPreferences_.reduceMotion = settings.value("reduce_motion", false).toBool();
    motionPreferences_.ecoVisuals = settings.value("eco_visuals", false).toBool();
    motionPreferences_.syncToBpm = settings.value("sync_to_bpm", false).toBool();
    motionPreferences_.expressiveMotion = settings.value("expressive_motion", false).toBool();
    settings.endGroup();
    settings.beginGroup("plugins");
    for (const auto& plugin : pluginManager_.plugins()) {
        if (settings.contains(QString::fromStdString(plugin.id)))
            pluginManager_.setEnabled(plugin.id, settings.value(QString::fromStdString(plugin.id)).toBool());
    }
    settings.endGroup();
    settings.beginGroup("ui");
    int savedFontSize = settings.value("font_size", 14).toInt();
    const int fontScaleVersion = settings.value("font_scale_version", 3).toInt();
    if (fontScaleVersion < 3) {
        if (savedFontSize > 32) savedFontSize = (savedFontSize + 2) / 5;
        settings.setValue("font_scale_version", 3);
    }
    interfaceFontSize_ = ventu::ui_ux::clampFontSize(savedFontSize);
    settings.endGroup();
}

void MainWindow::saveSettings() {
    QSettings settings;
    settings.beginGroup("generator");
    settings.setValue("style", styleBox_->currentText());
    settings.setValue("target", targetBox_->currentText());
    settings.setValue("key", keyBox_->currentText());
    settings.setValue("scale", scaleBox_->currentText());
    settings.setValue("sampler", samplerBox_->currentText());
    settings.setValue("timbre", timbreBox_->currentText());
    settings.setValue("rate", rateBox_->currentText());
    settings.setValue("export_format", exportFormatBox_->currentData().toInt());
    settings.setValue("bpm", bpmSpin_->value());
    settings.setValue("bars", barsSpin_->value());
    settings.setValue("variations", variationsSpin_->value());
    settings.setValue("seed", seedSpin_->value());
    settings.setValue("snare_offset", snareOffsetSpin_->value());
    settings.setValue("ratio", ratioSpin_->value());
    settings.setValue("swing", swingSlider_->value());
    settings.setValue("density", densitySlider_->value());
    settings.setValue("grit", gritSlider_->value());
    settings.setValue("saturation", saturationSlider_->value());
    settings.setValue("stereo", stereoSlider_->value());
    settings.setValue("hp", hpSlider_->value());
    settings.setValue("lp", lpSlider_->value());
    settings.setValue("triplets", tripletCheck_->isChecked());
    settings.setValue("humanize", humanizeCheck_->isChecked());
    settings.setValue("dust", dustCheck_->isChecked());
    settings.setValue("stochastic_enabled", stochasticCheck_->isChecked());
    settings.setValue("tpdf_dither", tpdfDitherCheck_->isChecked());
    settings.setValue("export_format", exportFormatBox_->currentData().toInt());
    settings.setValue("export_midi", midiExportCheck_->isChecked());
    settings.setValue("normalize_peak", normalizePeakCheck_->isChecked());
    settings.setValue("studio_maximum_quality", maximumQualityCheck_->isChecked());
    settings.setValue("target_peak_dbfs", targetPeakSpin_->value());
    settings.setValue("mastering_enabled", masteringCheck_->isChecked());
    settings.setValue("living_enhancement_enabled", livingEnhancementCheck_->isChecked());
    settings.setValue("export_format", exportFormatBox_->currentIndex());
    settings.setValue("stochastic_intensity", stochasticIntensitySlider_->value());
    settings.setValue("stochastic_trigger", stochasticTriggerBox_->currentIndex());
    unsigned int poolMask = 0u;
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect)
        if (stochasticPoolChecks_[effect]->isChecked()) poolMask |= (1u << effect);
    settings.setValue("stochastic_pool_mask", static_cast<uint>(poolMask));
    settings.setValue("stochastic_topology", stochasticTopologyBox_->currentIndex());
    const QString selectedTheme = themeBox_->currentData().toString();
    settings.setValue("theme", selectedTheme);
    settings.setValue("dark", selectedTheme == "dark");
    settings.setValue("output", outputPath_->text());
    settings.setValue("source_sample", sourceSamplePath_->text());
    settings.setValue("procedural_instrument", proceduralInstrumentPath_->text());
    settings.setValue("source_mix", sourceMixSlider_->value());
    settings.setValue("source_pitch", sourcePitchSpin_->value());
    const std::array<int, 4> chopSteps{4, 8, 16, 32};
    settings.setValue("source_chop_steps",
        chopSteps[static_cast<std::size_t>(sourceChopGridBox_->currentIndex())]);
    settings.setValue("reference_influence", referenceInfluenceSlider_->value());
    settings.endGroup();
    settings.beginGroup("plugins");
    for (const auto& plugin : pluginManager_.plugins())
        settings.setValue(QString::fromStdString(plugin.id), pluginManager_.isEnabled(plugin.id));
    settings.endGroup();
    settings.beginGroup("ui_motion");
    settings.setValue("reduce_motion", motionPreferences_.reduceMotion);
    settings.setValue("eco_visuals", motionPreferences_.ecoVisuals);
    settings.setValue("sync_to_bpm", motionPreferences_.syncToBpm);
    settings.setValue("expressive_motion", motionPreferences_.expressiveMotion);
    settings.endGroup();
    settings.beginGroup("ui");
    settings.setValue("font_size", interfaceFontSize_);
    settings.setValue("font_scale_version", 3);
    settings.endGroup();
    settings.sync();
}

void MainWindow::showMotionSettings() {
    QDialog dialog(this);
    dialog.setWindowTitle("Настройки движения интерфейса");
    dialog.setMinimumWidth(460);
    auto* layout = new QVBoxLayout(&dialog);
    auto* reduce = new ventu::ui_materials::MaterialToggle("Reduce Motion — убрать пространственное движение");
    auto* eco = new ventu::ui_materials::MaterialToggle("Eco / Low-CPU Visuals — отключить необязательные эффекты");
    auto* expressive = new ventu::ui_materials::MaterialToggle("Expressive Motion — усиленная пружинная кинетика");
    auto* sync = new ventu::ui_materials::MaterialToggle("Sync to Transport / BPM — ритмический индикатор");
    reduce->setChecked(motionPreferences_.reduceMotion);
    eco->setChecked(motionPreferences_.ecoVisuals);
    expressive->setChecked(motionPreferences_.expressiveMotion);
    sync->setChecked(motionPreferences_.syncToBpm);
    auto* note = new QLabel("BPM-синхронизация использует темп текущего проекта VentuSample. Внешний транспорт DAW пока не подключён. Reduce Motion и Eco отключают beat-индикатор и ограничивают переходы 80 мс; эти режимы имеют приоритет над Expressive Motion.");
    note->setWordWrap(true);
    layout->addWidget(reduce);
    layout->addWidget(eco);
    layout->addWidget(expressive);
    layout->addWidget(sync);
    layout->addWidget(note);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    applyMaterialPalette(&dialog,
        materialPaletteForTheme(themeBox_->currentData().toString()));
    if (dialog.exec() != QDialog::Accepted) return;
    motionPreferences_.reduceMotion = reduce->isChecked();
    motionPreferences_.ecoVisuals = eco->isChecked();
    motionPreferences_.expressiveMotion = expressive->isChecked();
    motionPreferences_.syncToBpm = sync->isChecked();
    applyMotionPreferences();
}


void MainWindow::saveViewSnapshot() {
    if (!tabs_ || !themeBox_) return;
    viewSnapshot_ = ViewSnapshot{
        tabs_->currentIndex(),
        themeBox_->currentData().toString(),
        motionPreferences_
    };
    if (restoreViewAction_) restoreViewAction_->setEnabled(true);
    if (statusLabel_) {
        statusLabel_->setText(
            "Снимок вида сохранён в текущем сеансе: вкладка, тема и профиль движения.");
    }
}

void MainWindow::restoreViewSnapshot() {
    if (!viewSnapshot_ || !tabs_ || !themeBox_) return;
    const ViewSnapshot snapshot = *viewSnapshot_;
    if (snapshot.tabIndex >= 0 && snapshot.tabIndex < tabs_->count()) {
        tabs_->setCurrentIndex(snapshot.tabIndex);
    }
    const int themeIndex = themeBox_->findData(snapshot.themeId);
    if (themeIndex >= 0) themeBox_->setCurrentIndex(themeIndex);
    motionPreferences_ = snapshot.motion;
    applyTheme();
    applyMotionPreferences();
    if (statusLabel_) {
        statusLabel_->setText(
            "Представление восстановлено. Параметры генерации и аудиоданные не изменялись.");
    }
}

void MainWindow::applyMotionPreferences() {
    if (draperyBanner_) draperyBanner_->setMotionPreferences(motionPreferences_);
    saveSettings();
    updateBeatSync();
}

void MainWindow::updateBeatSync() {
    if (!beatIndicator_ || !beatTimer_ || !bpmSpin_) return;
    const bool enabled = motionPreferences_.syncToBpm
        && !motionPreferences_.reduceMotion
        && !motionPreferences_.ecoVisuals;
    beatIndicator_->setVisible(enabled);
    if (!enabled) {
        beatTimer_->stop();
        return;
    }
    const int beatMs = 60000 / std::max(1, bpmSpin_->value());
    beatTimer_->setInterval(std::clamp(beatMs, 250, 1000));
    if (!beatTimer_->isActive()) beatTimer_->start();
}

void MainWindow::applyTheme() {
    const QString selectedTheme = themeBox_->currentData().toString();
    const auto theme = selectedTheme == QStringLiteral("studio")
        ? mora::ui::Theme::Studio
        : selectedTheme == QStringLiteral("moss")
        ? mora::ui::Theme::Mosscore
        : selectedTheme == QStringLiteral("lobster")
            ? mora::ui::Theme::LobsterNoir
            : selectedTheme == QStringLiteral("imperial")
                || selectedTheme == QStringLiteral("mora")
            ? mora::ui::Theme::Imperial
            : selectedTheme == QStringLiteral("dark")
                ? mora::ui::Theme::Dark
                : selectedTheme == QStringLiteral("light")
                    ? mora::ui::Theme::Light
                    : mora::ui::Theme::Amber;
    const auto palette = mora::ui::palette(theme);
    if (auto* brandStripe = findChild<QWidget*>(QStringLiteral("brandStripe"))) {
        const char* stripeColors[] = {
            palette.accent, palette.secondaryAccent, palette.signal
        };
        const auto segments = brandStripe->findChildren<QFrame*>(
            QString(), Qt::FindDirectChildrenOnly);
        for (int index = 0; index < segments.size() && index < 3; ++index) {
            segments.at(index)->setStyleSheet(
                QStringLiteral("background-color: %1; border: 0;")
                    .arg(QString::fromLatin1(stripeColors[index])));
        }
    }
    const QString page = QString::fromLatin1(palette.page);
    const QString surface = QString::fromLatin1(palette.surface);
    const QString ink = QString::fromLatin1(palette.ink);
    const QString secondary = QString::fromLatin1(palette.secondary);
    const QString muted = QString::fromLatin1(palette.muted);
    const QString border = QString::fromLatin1(palette.border);
    const QString accent = QString::fromLatin1(palette.accent);
    const QString accentHover = QString::fromLatin1(palette.accentHover);
    const QString onAccent = QString::fromLatin1(palette.onAccent);
    const QString signal = QString::fromLatin1(palette.signal);
    const QString onSignal = QString::fromLatin1(palette.onSignal);
    const QString selection = QString::fromLatin1(palette.selection);
    const QString focus = QString::fromLatin1(palette.focus);

    const QString style = QStringLiteral(R"QSS(
        QMenuBar {
            background: %1; color: %2; border-bottom: 1px solid %4;
            padding: 4px 8px; spacing: 4px;
        }
        QMenuBar::item {
            background: transparent; padding: 7px 12px; margin: 1px 2px;
            border: 1px solid transparent; border-radius: 6px;
        }
        QMenuBar::item:selected { background: %8; border-color: %4; }
        QMenu {
            background: %3; color: %2; border: 1px solid %4; padding: 6px;
        }
        QMenu::item { padding: 9px 26px; border-radius: 8px; }
        QMenu::item:selected { background: %8; }
        QStatusBar {
            background: %1; color: %5; border-top: 1px solid %4;
        }
        QMainWindow { background: %1; }
        QDialog { background: %1; color: %2; }
        QMainWindow::separator { background: %4; width: 1px; height: 1px; }
        QWidget {
            background: %1;
            color: %2;
            font-family: "Segoe UI", "Arial", "DejaVu Sans";
            font-size: 12pt;
        }
        QMainWindow { background: %1; }
        QGroupBox {
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 %3, stop:1 %1);
            border: 1px solid %4; border-left: 3px solid %6;
            border-radius: 16px; margin-top: 14px; padding: 16px 13px 13px; font-weight: 650;
        }
        QGroupBox::title {
            subcontrol-origin: margin; left: 12px; padding: 0 7px; color: %5;
            font-family: "Segoe UI", "Arial", "DejaVu Sans"; font-size: 12pt; font-weight: 700;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListWidget, QPlainTextEdit {
            min-height: 44px; background: %3; color: %2; border: 1px solid %4;
            border-radius: 11px; padding: 8px 10px; selection-background-color: %8; selection-color: %2;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QPlainTextEdit:focus {
            border: 1px solid %9;
        }
        QTabWidget::pane { border: 1px solid %4; border-radius: 14px; background: %3; top: -1px; }
        QTabBar::tab { padding: 10px 16px; border: 1px solid transparent; border-top-left-radius: 9px; border-top-right-radius: 9px; }
        QTabBar::tab:selected { border-color: %4; border-bottom-color: %6; }
        QGroupBox#materialPanel::title {
            color: transparent; background: transparent; border: 0;
            padding: 0; margin: 0;
        }
        QPushButton#materialButton,
        QPushButton#primaryButton,
        QPushButton#dangerButton {
            background: transparent; border: 0; padding: 10px 16px;
            min-height: 44px; border-radius: 8px;
        }
        QPushButton#materialButton:hover,
        QPushButton#materialButton:pressed,
        QPushButton#materialButton:disabled,
        QPushButton#materialButton:focus,
        QPushButton#primaryButton:hover,
        QPushButton#primaryButton:pressed,
        QPushButton#primaryButton:disabled,
        QPushButton#primaryButton:focus,
        QPushButton#dangerButton:hover,
        QPushButton#dangerButton:pressed,
        QPushButton#dangerButton:disabled,
        QPushButton#dangerButton:focus {
            background: transparent; border: 0; color: %2;
        }
        QSlider#materialSlider {
            background: transparent; border: 0; min-height: 46px;
        }
        QSlider#materialSlider::groove:horizontal {
            height: 9px; margin: 0 14px; background: transparent; border: 0;
        }
        QSlider#materialSlider::handle:horizontal {
            width: 28px; height: 28px; margin: -10px 0;
            background: transparent; border: 0;
        }
        QSlider#materialSlider::groove:vertical {
            width: 9px; margin: 14px 0; background: transparent; border: 0;
        }
        QSlider#materialSlider::handle:vertical {
            width: 28px; height: 28px; margin: 0 -10px;
            background: transparent; border: 0;
        }
        QCheckBox#materialToggle {
            background: transparent; border: 0; spacing: 10px; padding: 4px 2px;
            min-height: 30px;
        }
        QCheckBox#materialToggle::indicator,
        QCheckBox#materialToggle::indicator:checked,
        QCheckBox#materialToggle::indicator:unchecked,
        QCheckBox#materialToggle::indicator:disabled {
            width: 42px; height: 24px; background: transparent; border: 0;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListWidget, QPlainTextEdit {
            min-height: 40px;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %1, stop:0.12 %3, stop:1 %3);
            color: %2;
            border: 1px solid %4;
            border-top: 2px solid %1;
            border-bottom: 2px solid %4;
            border-radius: 9px; padding: 8px 10px;
            selection-background-color: %8; selection-color: %2;
        }
        QComboBox::drop-down {
            width: 30px; border-left: 1px solid %4;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:0.45 %3, stop:1 %1);
            border-top-right-radius: 6px; border-bottom-right-radius: 6px;
        }
        QSpinBox::up-button, QDoubleSpinBox::up-button,
        QSpinBox::down-button, QDoubleSpinBox::down-button {
            width: 22px; border-left: 1px solid %4;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:1 %3);
        }
        QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-position: top right; }
        QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-position: bottom right; }
        QPlainTextEdit { padding: 8px; font-family: "Cascadia Mono", "Consolas", monospace; }
        QListWidget { padding: 8px; }
        QLabel#instrumentReadout {
            background: qradialgradient(cx:0.5, cy:0.15, radius:1.0, fx:0.5, fy:0.15,
                stop:0 %3, stop:1 %1);
            color: %6; border: 1px solid %4;
            border-top: 1px solid %5; border-bottom: 2px solid %1;
            border-radius: 9px; padding: 6px 9px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 10pt; font-weight: 800;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QListWidget:focus, QPlainTextEdit:focus, QPushButton:focus {
            border: 2px solid %9;
        }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %3, stop:1 %1);
            color: %2; border: 1px solid %4; border-top-color: %5;
            border-radius: 10px; padding: 10px 16px; min-height: 44px;
        }
        QPushButton:hover { border-color: %10; background: %5; }
        QPushButton:pressed {
            background: %8; border-style: inset; padding-top: 11px; padding-bottom: 9px;
        }
        QPushButton:disabled { color: %13; background: %1; border: 1px solid %4; min-height: 44px; }
        QPushButton#primaryButton { background: %6; color: %11; border: 1px solid %6; font-weight: 750; }
        QPushButton#primaryButton:hover { background: %7; border-color: %7; color: %12; }
        QPushButton#dangerButton { background: %7; color: %12; border: 1px solid %7; font-weight: 700; }
        QPushButton#dangerButton:hover { border-color: %10; }
        QSlider::groove:horizontal { height: 5px; background: %4; border-radius: 3px; }
        QSlider::sub-page:horizontal { background: %6; border-radius: 3px; }
        QSlider::handle:horizontal { background: %3; border: 2px solid %6; width: 17px; margin: -7px 0; border-radius: 10px; }
        QProgressBar { background: %1; color: %2; border: 1px solid %4; border-radius: 10px; min-height: 10px; text-align: center; }
        QProgressBar::chunk { background: %6; border-radius: 6px; }
        QLabel#paletteBadge { color: %11; background: %6; border: 1px solid %6; border-radius: 9px; padding: 5px 9px; font-size: 12px; font-weight: 800; }
        QLabel#brandTitle { color: %6; font-family: "Georgia", "Cambria", "Times New Roman"; font-size: 22px; font-weight: 800; }
        QLabel#brandSubtitle, QLabel#fieldLabel { color: %5; font-size: 12px; font-weight: 700; }
        QLabel#heroTitle { color: %5; font-family: "Georgia", "Cambria", "Times New Roman"; font-size: 20px; font-weight: 750; }
        QLabel#heroSubtitle, QLabel#mutedText { color: %13; }
        QLabel#statusPill { color: %11; background: %6; border: 1px solid %6; border-radius: 10px; padding: 9px 13px; font-size: 10px; font-weight: 800; }
        QLabel#beatIndicator { color: %11; background: %6; border: 1px solid %6; border-radius: 10px; padding: 5px 8px; font-size: 10px; font-weight: 800; }
        QFrame#shellNavigation, QFrame#shellInspector {
            background: %3; border: 1px solid %4; border-radius: 12px;
        }
        QLabel#inspectorValue { color: %2; font-weight: 650; }
        QListWidget#workspaceNavigation {
            background: transparent; border: 0; padding: 4px;
        }
        QListWidget#workspaceNavigation::item {
            min-height: 34px; padding: 8px; border-radius: 10px;
        }
        QListWidget#workspaceNavigation::item:selected {
            background: %8; color: %6; border-left: 3px solid %6;
        }
        QSplitter::handle { background: %4; width: 3px; }
        QSplitter::handle:hover { background: %6; }
        QTabWidget::pane { border: 1px solid %4; border-radius: 12px; top: -1px; }
        QTabBar::tab { background: %3; color: %5; border: 1px solid %4; padding: 11px 17px; margin-right: 5px; border-top-left-radius: 10px; border-top-right-radius: 10px; }
        QTabBar::tab:hover { border-color: %10; }
        QTabBar::tab:selected { color: %2; background: %1; border-bottom: 3px solid %6; }
        QCheckBox { spacing: 9px; padding: 3px; }
        QCheckBox::indicator {
            width: 22px; height: 22px; border: 1px solid %4;
            border-top: 1px solid %5; border-bottom: 2px solid %1;
            border-radius: 8px;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:0.45 %3, stop:1 %1);
        }
        QCheckBox::indicator:checked {
            background: qradialgradient(cx:0.35, cy:0.25, radius:1.0, fx:0.35, fy:0.25,
                stop:0 %7, stop:0.45 %6, stop:1 %1);
            border: 1px solid %6;
        }
        QPushButton#primaryButton, QPushButton#dangerButton {
            background: transparent; border: 0; padding: 10px 16px;
            min-height: 32px; border-radius: 0;
        }
        QPushButton#primaryButton:hover, QPushButton#primaryButton:pressed,
        QPushButton#primaryButton:disabled, QPushButton#primaryButton:focus,
        QPushButton#dangerButton:hover, QPushButton#dangerButton:pressed,
        QPushButton#dangerButton:disabled, QPushButton#dangerButton:focus {
            background: transparent; border: 0;
        }
        QListWidget::item { padding: 7px; }
        QListWidget::item:selected { background: %8; color: %2; }

        QDialog { background: %1; color: %2; }
        QFrame { border-color: %4; }
        QPushButton#studioHeaderAction {
            background: %3; color: %5; border: 1px solid %4;
            border-radius: 7px; padding: 6px 11px;
            min-height: 30px; font-size: 8pt; font-weight: 800;
        }
        QPushButton#studioHeaderAction:hover {
            background: %8; color: %6; border-color: %6;
        }
        QFrame#studioPanel, QFrame#studioStatus,
        QFrame#studioSidePanel, QFrame#studioCenterPanel {
            background: %3; border: 1px solid %4; border-radius: 11px;
        }
        QWidget#ventuStudioShell { background: %1; }
        QFrame#studioSidePanel { background: %3; }
        QFrame#studioCenterPanel { background: %3; }
        QLabel#studioPanelTitle {
            color: %2; font-size: 10pt; font-weight: 800;
            padding: 2px 0;
        }
        QLabel#studioEyebrow {
            color: %5; font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 8pt; font-weight: 700;
        }
        QLabel#studioTagStrip {
            color: %6; background: %1; border: 1px solid %4;
            border-radius: 7px; padding: 7px 8px; font-size: 8pt; font-weight: 700;
        }
        QLabel#studioTransportChip {
            color: %2; background: %3; border: 1px solid %4;
            border-radius: 7px; padding: 8px 13px; font-weight: 800;
        }
        QPlainTextEdit#studioPrompt, QPlainTextEdit#studioHistoryLog {
            background: %1; color: %2; border: 1px solid %4;
            border-radius: 8px; padding: 9px;
            selection-background-color: %8; selection-color: %2;
        }
        QLineEdit#studioLibrarySearch {
            background: %1; color: %2; border: 1px solid %4;
            border-radius: 8px; padding: 8px 10px; min-height: 34px;
        }
        QListWidget#studioSampleLibrary {
            background: %1; color: %2; alternate-background-color: %3;
            border: 1px solid %4; border-radius: 8px;
            selection-background-color: %8; selection-color: %2;
        }
        QListWidget#studioSampleLibrary::item {
            padding: 10px 8px; border-bottom: 1px solid %4; min-height: 30px;
        }
        QListWidget#studioSampleLibrary::item:selected {
            background: %8; border-left: 3px solid %6;
        }
        QScrollArea#studioSettingsScroll { background: transparent; border: 0; }
        QTabBar#studioWorkspaceNav { background: transparent; }
        QTabBar#studioWorkspaceNav::tab {
            background: %3; color: %5; border: 1px solid %4;
            padding: 10px 16px; min-height: 30px; margin-right: 5px;
            border-radius: 8px; font-size: 9pt; font-weight: 750;
        }
        QTabBar#studioWorkspaceNav::tab:hover { color: %2; border-color: %10; }
        QTabBar#studioWorkspaceNav::tab:selected {
            background: %8; color: %6; border: 1px solid %6;
        }
        QTabWidget#generatorPages::pane { border: 0; padding: 0; background: transparent; }
        QFrame#studioDivider { color: %4; background: %4; border: 0; }
        QTabWidget#generatorPages::pane,
        QTabWidget#arrangementTabs::pane {
            background: %1; border: 1px solid %4; border-radius: 10px;
            top: -1px; padding: 4px;
        }
        QTabWidget#generatorPages QTabBar::tab,
        QTabWidget#arrangementTabs QTabBar::tab {
            padding: 8px 13px; min-height: 28px; font-size: 9pt;
        }
        QWidget#generatorPages QGroupBox {
            margin-top: 10px; padding: 10px 10px 8px;
        }
        QWidget#generatorPages QGroupBox::title {
            font-size: 8pt; padding: 0 5px;
        }
        QTreeWidget {
            background: %3; alternate-background-color: %1; color: %2;
            border: 1px solid %4; border-radius: 8px;
            selection-background-color: %8; selection-color: %2;
        }
        QTreeWidget::item { padding: 5px 8px; border-bottom: 1px solid %4; }
        QTreeWidget::item:selected { background: %8; color: %2; }
        QHeaderView::section {
            background: %3; color: %5; border: 0;
            border-bottom: 1px solid %4; padding: 7px 9px;
            font-size: 8pt; font-weight: 750;
        }
        QSplitter::handle { background: %4; }
        QSplitter::handle:hover { background: %6; }
        QTabBar::tab:!selected { margin-top: 3px; }
        QTableView, QTableWidget {
            background: %3; alternate-background-color: %1;
            color: %2; gridline-color: %4;
            border: 1px solid %4; border-radius: 10px;
            selection-background-color: %8; selection-color: %2;
        }
        QHeaderView::section {
            background: %3; color: %5; border: 0;
            border-right: 1px solid %4; border-bottom: 1px solid %4;
            padding: 9px 11px; font-weight: 700;
        }
        QScrollBar:horizontal {
            background: %1; height: 12px; margin: 2px;
            border: 1px solid %4; border-radius: 6px;
        }
        QScrollBar::handle:horizontal {
            background: %4; min-width: 30px; border-radius: 8px;
        }
        QScrollBar::handle:horizontal:hover { background: %6; }
        QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal { width: 0; }
        QToolTip {
            background: %3; color: %2; border: 1px solid %4;
            padding: 7px 9px; border-radius: 8px;
        }

        QToolTip { background: %3; color: %2; border: 1px solid %4; padding: 6px 8px; }
        QScrollBar:vertical { background: %1; width: 12px; margin: 2px; }
        QScrollBar::handle:vertical { background: %4; min-height: 28px; border-radius: 3px; }
        QScrollBar::handle:vertical:hover { background: %10; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }

        /* IVHS workstation polish: editorial hierarchy, clear controls, tactile panels. */
        QWidget { font-family: "Inter", "Segoe UI Variable", "Segoe UI", "Arial", sans-serif; }
        QLabel#brandTitle { font-family: "Inter", "Segoe UI Variable", "Segoe UI", sans-serif; font-size: 22pt; font-weight: 800; }
        QLabel#brandSubtitle, QLabel#fieldLabel { font-family: "IBM Plex Mono", "Cascadia Mono", "Consolas", monospace; font-size: 9pt; font-weight: 700; }
        QLabel#heroTitle { font-family: "Inter", "Segoe UI Variable", "Segoe UI", sans-serif; font-size: 20pt; font-weight: 750; }
        QGroupBox { border-radius: 12px; padding: 18px 14px 14px; }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListWidget, QPlainTextEdit { min-height: 42px; border-radius: 9px; padding: 8px 11px; }
        QPushButton { min-height: 42px; border-radius: 9px; padding: 9px 16px; font-weight: 650; }
        QPushButton#primaryButton, QPushButton#dangerButton { min-height: 42px; border-radius: 9px; padding: 9px 17px; }
        QTabWidget::pane { border-radius: 11px; padding: 5px; }
        QTabBar::tab { padding: 10px 16px; border-top-left-radius: 8px; border-top-right-radius: 8px; }
        QHeaderView::section { padding: 10px 12px; font-family: "IBM Plex Mono", "Cascadia Mono", "Consolas", monospace; font-size: 9pt; font-weight: 700; }
        QTableView, QTableWidget { alternate-background-color: %1; border-radius: 10px; }
        QScrollBar:vertical { width: 11px; margin: 3px; }
        QScrollBar::handle:vertical { min-height: 30px; border-radius: 5px; }
        QScrollBar:horizontal { height: 11px; margin: 3px; }
        QScrollBar::handle:horizontal { min-width: 30px; border-radius: 5px; }
        QToolTip { padding: 8px 10px; border-radius: 8px; }
        QTabWidget::pane {
            border: 1px solid %4; border-radius: 14px; top: -1px;
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 %3, stop:1 %1);
        }
        QTabBar::tab {
            min-height: 34px; padding: 7px 15px; margin-right: 4px;
            color: %5; background: %1; border: 1px solid transparent;
            border-top-left-radius: 9px; border-top-right-radius: 9px;
        }
        QTabBar::tab:selected {
            color: %2; background: %3; border-color: %4; border-bottom-color: %6;
        }
        QTabBar::tab:hover:!selected { background: %8; color: %2; }
        QSplitter::handle { background: %4; }
        QSplitter::handle:hover { background: %6; }
        QScrollBar:vertical {
            width: 11px; margin: 4px 2px; background: transparent;
        }
        QScrollBar:horizontal {
            height: 11px; margin: 2px 4px; background: transparent;
        }
        QScrollBar::handle:vertical, QScrollBar::handle:horizontal {
            min-width: 30px; min-height: 30px; border-radius: 5px;
            background: %4;
        }
        QScrollBar::handle:vertical:hover, QScrollBar::handle:horizontal:hover {
            background: %6;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0; height: 0; border: 0; background: transparent;
        }
        QSlider::groove:horizontal {
            height: 6px; border-radius: 3px; background: %4;
        }
        QSlider::handle:horizontal {
            width: 16px; margin: -5px 0; border-radius: 8px;
            background: %6; border: 1px solid %9;
        }
        QSlider::sub-page:horizontal { border-radius: 3px; background: %6; }
        QProgressBar {
            min-height: 8px; max-height: 12px; border: 1px solid %4;
            border-radius: 6px; background: %3; text-align: center;
        }
        QProgressBar::chunk {
            border-radius: 5px;
            background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 %6, stop:1 %7);
        }
    )QSS").arg(page, ink, surface, border, secondary, accent, signal, selection, focus, accentHover)
        .arg(onAccent).arg(onSignal).arg(muted);
    QString scalableStyle = style;
    scalableStyle.replace(QStringLiteral("font-size: 12pt"),
                          QString("font-size: %1pt").arg(interfaceFontSize_));
    scalableStyle += QStringLiteral("\n") + ventu::ui_theme::conceptStyleSheet(palette);

    QPalette appPalette = qApp->palette();
    appPalette.setColor(QPalette::Window, QColor(page));
    appPalette.setColor(QPalette::WindowText, QColor(ink));
    appPalette.setColor(QPalette::Base, QColor(surface));
    appPalette.setColor(QPalette::AlternateBase, QColor(page));
    appPalette.setColor(QPalette::Text, QColor(ink));
    appPalette.setColor(QPalette::Button, QColor(surface));
    appPalette.setColor(QPalette::ButtonText, QColor(ink));
    appPalette.setColor(QPalette::Highlight, QColor(accent));
    appPalette.setColor(QPalette::HighlightedText, QColor(onAccent));
    appPalette.setColor(QPalette::Mid, QColor(border));
    appPalette.setColor(QPalette::Midlight, QColor(border));
    appPalette.setColor(QPalette::PlaceholderText, QColor(muted));
    appPalette.setColor(QPalette::Link, QColor(accent));
    appPalette.setColor(QPalette::BrightText, QColor(accentHover));
    qApp->setPalette(appPalette);
    qApp->setStyleSheet(ventu::ui_theme::conceptStyleSheet(palette));

    setStyleSheet(scalableStyle);

    // A small number of major containers get native depth; keep inner controls crisp.
    for (QGroupBox* panel : findChildren<QGroupBox*>()) {
        if (panel->graphicsEffect()) continue;
        auto* shadow = new QGraphicsDropShadowEffect(panel);
        shadow->setBlurRadius(22.0);
        shadow->setOffset(0.0, 7.0);
        shadow->setColor(QColor(0, 0, 0, 118));
        panel->setGraphicsEffect(shadow);
    }

    applyMaterialPalette(this,
        materialPaletteForTheme(selectedTheme));
}

void MainWindow::adjustInterfaceFont(int delta) {
    interfaceFontSize_ = ventu::ui_ux::clampFontSize(interfaceFontSize_ + delta);
    applyTheme();
    saveSettings();
    statusLabel_->setText(QString("Размер интерфейса: %1 pt").arg(interfaceFontSize_));
}

void MainWindow::resetInterfaceFont() {
    interfaceFontSize_ = 14;
    applyTheme();
    saveSettings();
    statusLabel_->setText("Размер интерфейса сброшен: 12 pt");
}

ventu::Parameters MainWindow::parameters() const {
    ventu::Parameters p;
    p.style = static_cast<ventu::Style>(styleBox_->currentIndex());
    p.target = static_cast<ventu::Target>(targetBox_->currentIndex());
    p.rootNote = keyBox_->currentIndex();
    p.scale = static_cast<ventu::Scale>(scaleBox_->currentIndex());
    p.sampler = static_cast<ventu::Sampler>(samplerBox_->currentIndex());
    p.timbre = static_cast<ventu::Timbre>(timbreBox_->currentIndex());
    p.bpm = bpmSpin_->value();
    p.bars = barsSpin_->value();
    p.variations = variationsSpin_->value();
    p.seed = seedSpin_->value();
    p.swingPercent = swingSlider_->value();
    p.densityPercent = densitySlider_->value();
    p.gritPercent = gritSlider_->value();
    p.saturationPercent = saturationSlider_->value();
    p.stereoPercent = stereoSlider_->value();
    p.highPassHz = hpSlider_->value();
    p.lowPassHz = lpSlider_->value();
    p.snareOffsetMs = snareOffsetSpin_->value();
    p.sampleRate = rateBox_->currentText().toInt();
    p.exportSampleFormat = static_cast<ventu::WavSampleFormat>(
        exportFormatBox_->currentData().toInt());
    p.sourceSamplePath = sourceSamplePath_->text().trimmed().toUtf8().toStdString();
    p.proceduralInstrumentPath = proceduralInstrumentPath_->text().trimmed().toUtf8().toStdString();
    p.sourceMixPercent = sourceMixSlider_->value();
    p.sourcePitchSemitones = sourcePitchSpin_->value();
    const std::array<int, 4> chopSteps{4, 8, 16, 32};
    p.sourceChopSteps = chopSteps[static_cast<std::size_t>(sourceChopGridBox_->currentIndex())];
    p.busCompressionRatio = ratioSpin_->value();
    p.tripletRolls = tripletCheck_->isChecked();
    p.microHumanize = humanizeCheck_->isChecked();
    p.vinylDust = dustCheck_->isChecked();
    p.stochasticEnabled = stochasticCheck_->isChecked();
    p.tpdfDither = tpdfDitherCheck_->isChecked();
    p.exportSampleFormat = static_cast<ventu::WavSampleFormat>(exportFormatBox_->currentData().toInt());
    p.exportMidi = midiExportCheck_->isChecked();
    p.normalizePeak = normalizePeakCheck_->isChecked();
    p.studioMaximumQualityEnabled = maximumQualityCheck_->isChecked();
    p.targetPeakDbfs = targetPeakSpin_->value();
    p.masteringEnabled = masteringCheck_->isChecked();
    p.livingEnhancementEnabled = livingEnhancementCheck_->isChecked();
    p.exportFormat = static_cast<ventu::WavSampleFormat>(exportFormatBox_->currentIndex());
    p.stochasticIntensityPercent = stochasticIntensitySlider_->value();
    p.stochasticTriggerMode = stochasticTriggerBox_->currentIndex();
    p.stochasticTopology = stochasticTopologyBox_->currentIndex();
    p.stochasticPluginMask = 0u;
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect)
        if (stochasticPoolChecks_[effect]->isChecked()) p.stochasticPluginMask |= (1u << effect);
    return p;
}

void MainWindow::applyParameters(const ventu::Parameters& p) {
    styleBox_->setCurrentIndex(static_cast<int>(p.style));
    targetBox_->setCurrentIndex(static_cast<int>(p.target));
    keyBox_->setCurrentIndex(p.rootNote);
    scaleBox_->setCurrentIndex(static_cast<int>(p.scale));
    samplerBox_->setCurrentIndex(static_cast<int>(p.sampler));
    timbreBox_->setCurrentIndex(static_cast<int>(p.timbre));
    proceduralInstrumentPath_->setText(QString::fromUtf8(p.proceduralInstrumentPath.c_str()));
    rateBox_->setCurrentText(QString::number(p.sampleRate));
    const int exportIndex = exportFormatBox_->findData(
        static_cast<int>(p.exportSampleFormat));
    if (exportIndex >= 0) exportFormatBox_->setCurrentIndex(exportIndex);
    bpmSpin_->setValue(p.bpm);
    barsSpin_->setValue(p.bars);
    variationsSpin_->setValue(p.variations);
    seedSpin_->setValue(p.seed);
    snareOffsetSpin_->setValue(p.snareOffsetMs);
    ratioSpin_->setValue(p.busCompressionRatio);
    swingSlider_->setValue(p.swingPercent);
    densitySlider_->setValue(p.densityPercent);
    gritSlider_->setValue(p.gritPercent);
    saturationSlider_->setValue(p.saturationPercent);
    stereoSlider_->setValue(p.stereoPercent);
    hpSlider_->setValue(p.highPassHz);
    lpSlider_->setValue(p.lowPassHz);
    tripletCheck_->setChecked(p.tripletRolls);
    humanizeCheck_->setChecked(p.microHumanize);
    dustCheck_->setChecked(p.vinylDust);
    stochasticCheck_->setChecked(p.stochasticEnabled);
    exportFormatBox_->setCurrentIndex(exportFormatBox_->findData(static_cast<int>(p.exportSampleFormat)));
    tpdfDitherCheck_->setChecked(p.tpdfDither);
    midiExportCheck_->setChecked(p.exportMidi);
    normalizePeakCheck_->setChecked(p.normalizePeak);
    maximumQualityCheck_->setChecked(p.studioMaximumQualityEnabled);
    targetPeakSpin_->setValue(p.targetPeakDbfs);
    masteringCheck_->setChecked(p.masteringEnabled);
    livingEnhancementCheck_->setChecked(p.livingEnhancementEnabled);
    exportFormatBox_->setCurrentIndex(static_cast<int>(p.exportFormat));
    stochasticIntensitySlider_->setValue(p.stochasticIntensityPercent);
    stochasticTriggerBox_->setCurrentIndex(p.stochasticTriggerMode);
    stochasticTopologyBox_->setCurrentIndex(p.stochasticTopology);
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect)
        stochasticPoolChecks_[effect]->setChecked((p.stochasticPluginMask & (1u << effect)) != 0u);
    sourceMixSlider_->setValue(p.sourceMixPercent);
    sourceMixValue_->setText(QString::number(p.sourceMixPercent));
    sourcePitchSpin_->setValue(p.sourcePitchSemitones);
    sourceChopGridBox_->setCurrentIndex(p.sourceChopSteps == 8 ? 1
        : p.sourceChopSteps == 16 ? 2 : p.sourceChopSteps == 32 ? 3 : 0);
    updateBeatSync();
}


void MainWindow::applyParametersUndoable(const ventu::Parameters& next, const QString& label) {
    const auto previous = parameters();
    if (!undoStack_) {
        applyParameters(next);
        saveSettings();
        return;
    }
    undoStack_->push(new ParametersUndoCommand(
        [this](const ventu::Parameters& value) {
            applyParameters(value);
            saveSettings();
        },
        previous, next, label));
}

void MainWindow::savePreset() {
    const auto current = parameters();
    const auto issue = ventu::validate(current);
    if (!issue.empty()) {
        QMessageBox::warning(this, "Нельзя сохранить пресет", q(issue));
        return;
    }
    const QString name = QInputDialog::getText(
        this, "Сохранить пресет", "Название пресета:",
        QLineEdit::Normal, QString(), nullptr).trimmed();
    if (name.isEmpty()) return;

    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + "/presets";
    if (!QDir().mkpath(directory)) {
        QMessageBox::warning(this, "Папка пресетов", "Не удалось создать локальную папку пресетов.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, "Сохранить пресет", QDir(directory).filePath(name + ".json"),
        "VentuSample preset (*.json)");
    if (path.isEmpty()) return;
    const bool includeSeed = QMessageBox::question(
        this, "Seed вариации",
        "Зафиксировать seed в файле пресета? По умолчанию seed не сохраняется.",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    QString error;
    if (!ventu::presets::saveToFile(path, name, current, includeSeed, error)) {
        QMessageBox::warning(this, "Не удалось сохранить пресет", error);
        return;
    }
    appendLog(QString("PRESET SAVED  %1").arg(QFileInfo(path).fileName()));
    statusLabel_->setText(QString("Пресет «%1» сохранён локально.").arg(name));
}

void MainWindow::loadPreset() {
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + "/presets";
    const QString path = QFileDialog::getOpenFileName(
        this, "Загрузить пресет", directory, "VentuSample preset (*.json)");
    if (path.isEmpty()) return;
    ventu::Parameters restored;
    QString name;
    QString error;
    if (!ventu::presets::loadFromFile(path, parameters(), restored, name, error)) {
        QMessageBox::warning(this, "Пресет не загружен", error);
        return;
    }
    applyParametersUndoable(restored, QString("Загрузить пресет «%1»").arg(name));
    appendLog(QString("PRESET LOADED  %1").arg(name));
    statusLabel_->setText(QString("Загружен пресет «%1».").arg(name));
}

void MainWindow::capturePresetA() {
    const auto current = parameters();
    const auto issue = ventu::validate(current);
    if (!issue.empty()) {
        QMessageBox::warning(this, "Слот A", q(issue));
        return;
    }
    presetA_ = current;
    presetShowsA_ = true;
    statusLabel_->setText("Параметры текущей сессии сохранены в слот A.");
}

void MainWindow::capturePresetB() {
    const auto current = parameters();
    const auto issue = ventu::validate(current);
    if (!issue.empty()) {
        QMessageBox::warning(this, "Слот B", q(issue));
        return;
    }
    presetB_ = current;
    presetShowsA_ = false;
    statusLabel_->setText("Параметры текущей сессии сохранены в слот B.");
}

void MainWindow::switchPresetSlots() {
    if (!presetA_ || !presetB_) {
        QMessageBox::information(this, "Сравнение A / B",
            "Сначала сохрани параметры в оба слота A и B.");
        return;
    }
    if (presetShowsA_) {
        applyParametersUndoable(*presetB_, QStringLiteral("Переключить на слот B"));
        presetShowsA_ = false;
        statusLabel_->setText("Активен набор B.");
    } else {
        applyParametersUndoable(*presetA_, QStringLiteral("Переключить на слот A"));
        presetShowsA_ = true;
        statusLabel_->setText("Активен набор A.");
    }
}

void MainWindow::setBusy(bool busy) {
    generateButton_->setEnabled(!busy);
    if (compositionButton_) {
        compositionButton_->setEnabled(!busy);
        compositionButton_->setText(busy ? "РЕНДЕР COMPOSITION REWORK…" : "ПЕРЕСОБРАТЬ В КОМПОЗИЦИЮ");
    }
    generateButton_->setText(busy ? "СОЗДАНИЕ НАБОРА СЭМПЛОВ…" : "СОЗДАТЬ SAMPLE PACK");
    cancelButton_->setEnabled(busy && !cancelRequested_.load(std::memory_order_relaxed));
    if (busy) {
        statusLabel_->setText("Рендеринг выполняется в рабочем потоке. Прогресс отражает готовые WAV-файлы.");
    }
}

void MainWindow::appendLog(const QString& message) {
    log_->appendPlainText(message);
}

void MainWindow::startFullSongGeneration() {
    bool accepted = false;
    const QString prompt = QInputDialog::getMultiLineText(
        this, "Ventu Music Engine", "Опиши полноценную композицию:",
        "Cinematic modern trap, soulful minor-key harmony, heavyweight drums,\n"
        "deep sub bass, expressive lead motifs, wide atmospheric textures.",
        &accepted);
    if (!accepted || prompt.trimmed().isEmpty()) return;

    const QString lyrics = QInputDialog::getMultiLineText(
        this, "Ventu Music Engine", "Текст вокала (можно оставить пустым):", "", &accepted);
    if (!accepted) return;

    const int bpm = QInputDialog::getInt(
        this, "Ventu Music Engine", "Темп / BPM:", 93, 55, 190, 1, &accepted);
    if (!accepted) return;
    const int duration = QInputDialog::getInt(
        this, "Ventu Music Engine", "Длительность в секундах:", 45, 8, 120, 1, &accepted);
    if (!accepted) return;
    const QString key = QInputDialog::getText(
        this, "Ventu Music Engine", "Тональность:", QLineEdit::Normal,
        "D minor", &accepted);
    if (!accepted || key.trimmed().isEmpty()) return;

    const QString outputRoot = QFileDialog::getExistingDirectory(
        this, "Папка для готовой композиции", lastOutputDirectory_);
    if (outputRoot.isEmpty()) return;

    const QString runId = QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
    const QString outputDirectory = QDir(outputRoot).filePath("VentuSong_" + runId);
    const QString requestDirectory = QStandardPaths::writableLocation(
        QStandardPaths::AppLocalDataLocation);
    if (requestDirectory.isEmpty() || !QDir().mkpath(requestDirectory) ||
        !QDir().mkpath(outputDirectory)) {
        QMessageBox::warning(this, "Ventu Music Engine",
                             "Не удалось подготовить папки для генерации.");
        return;
    }

    const QString requestPath = QDir(requestDirectory).filePath(
        "music-request-" + runId + ".json");
    QJsonObject request{
        {"Prompt", prompt},
        {"Lyrics", lyrics},
        {"Style", "auto"},
        {"Mood", "auto"},
        {"Key", key.trimmed()},
        {"TempoBpm", bpm},
        {"DurationSeconds", duration},
        {"SampleRate", 44100},
        {"Seed", static_cast<int>(qHash(runId) & 0x7fffffff)},
        {"GenerateVocals", !lyrics.trimmed().isEmpty()},
        {"ExportStems", true},
        {"ExportMidi", true},
        {"ExportPcm24", true},
        {"OutputDirectory", outputDirectory},
        {"MasterCeilingDbfs", -1.0}
    };

    QFile requestFile(requestPath);
    if (!requestFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Ventu Music Engine",
                             "Не удалось записать запрос: " + requestFile.errorString());
        return;
    }
    requestFile.write(QJsonDocument(request).toJson(QJsonDocument::Indented));
    requestFile.close();

#ifdef Q_OS_WIN
    const QString executableName = "Ventu.MusicEngine.exe";
#else
    const QString executableName = "Ventu.MusicEngine";
#endif
    QString enginePath;
    QDir searchDirectory(QCoreApplication::applicationDirPath());
    for (int level = 0; level < 4 && enginePath.isEmpty(); ++level) {
        const QString candidate = searchDirectory.filePath(
            "music-engine/" + executableName);
        if (QFileInfo::exists(candidate)) enginePath = candidate;
        if (!searchDirectory.cdUp()) break;
    }
    if (enginePath.isEmpty()) {
        QFile::remove(requestPath);
        QMessageBox::warning(this, "Ventu Music Engine",
            "Не найден упакованный C# движок. Пересобери Ventu с установленным .NET 10 SDK "
            "и параметром VENTU_BUILD_CSHARP_MUSIC_ENGINE=ON.");
        return;
    }

    auto* process = new QProcess(this);
    connect(process, &QProcess::finished, this,
        [this, process, requestPath, outputDirectory](int exitCode,
                                                       QProcess::ExitStatus exitStatus) {
            const QString stdoutText = QString::fromUtf8(process->readAllStandardOutput()).trimmed();
            const QString stderrText = QString::fromUtf8(process->readAllStandardError()).trimmed();
            QFile::remove(requestPath);
            if (exitStatus == QProcess::NormalExit && exitCode == 0) {
                appendLog("VENTU MUSIC ENGINE · generated full song · " + outputDirectory);
                if (!stdoutText.isEmpty()) appendLog(stdoutText.left(4000));
                QMessageBox::information(this, "Композиция создана",
                    "Готовы мастер, стемы, MIDI и generation manifest:\n" + outputDirectory);
            } else {
                appendLog("VENTU MUSIC ENGINE · failed · " + stderrText);
                QMessageBox::warning(this, "Ошибка генерации",
                    stderrText.isEmpty() ? "Движок завершился с кодом " +
                        QString::number(exitCode) : stderrText);
            }
            process->deleteLater();
        });
    connect(process, &QProcess::errorOccurred, this,
        [this, process, requestPath](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                QFile::remove(requestPath);
                QMessageBox::warning(this, "Ventu Music Engine",
                                     "Не удалось запустить движок: " + process->errorString());
                process->deleteLater();
            }
        });

    process->start(enginePath, {"--request", requestPath});
    appendLog("VENTU MUSIC ENGINE · starting · " + enginePath);
}

void MainWindow::startGeneration() {
    if (worker_.joinable()) worker_.join();
    const auto p = parameters();
    const auto issue = ventu::validate(p);
    if (!issue.empty()) {
        QMessageBox::warning(this, "Проверь параметры", q(issue));
        return;
    }
    QString destination = outputPath_->text().trimmed();
    if (destination.isEmpty()) {
        QMessageBox::warning(this, "Нет папки экспорта", "Выбери папку, куда сохранить WAV и manifest.");
        return;
    }
    const QString canonical = QDir::cleanPath(destination);
    const auto reply = QMessageBox::question(this, "Создать набор сэмплов",
        QString("Сгенерировать %1 вариаций профиля %2 и сохранить в:\n%3 ?")
            .arg(p.variations).arg(q(ventu::toString(p.style)), canonical),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Yes);
    if (reply != QMessageBox::Yes) return;

    saveSettings();
    filesList_->clear();
    lastOutputDirectory_ = canonical;
    openFolderButton_->setEnabled(false);
    cancelRequested_.store(false, std::memory_order_relaxed);
    const int renderSteps = p.variations * (p.target == ventu::Target::OneShotKit ? 8 : 1);
    progress_->setRange(0, renderSteps);
    progress_->setValue(0);
    setBusy(true);
    appendLog(QString("START  %1 BPM · %2 bars · %3 variants · seed %4")
        .arg(p.bpm).arg(p.bars).arg(p.variations).arg(p.seed));
    appendLog(QString("PROFILE  %1 / %2 / %3 / %4 Hz / %5")
        .arg(q(ventu::toString(p.style)), q(ventu::toString(p.target)), q(ventu::toString(p.sampler)))
        .arg(p.sampleRate));
    const QString exportFormat = p.exportSampleFormat == ventu::WavSampleFormat::Pcm16
        ? QStringLiteral("PCM16")
        : p.exportSampleFormat == ventu::WavSampleFormat::Pcm24
            ? QStringLiteral("PCM24") : QStringLiteral("Float32");
    appendLog(QString("KEY  %1 · scale: %2")
        .arg(keyBox_->currentText(), q(ventu::toString(p.scale))));
    appendLog(QString("WAV EXPORT  %1 · TPDF %2")
        .arg(exportFormat, p.tpdfDither ? QStringLiteral("on") : QStringLiteral("off")));

    try {
        worker_ = std::thread([this, p, canonical] {
            ventu::BatchResult result;
            try {
                result = ventu::generatePack(
                    p, pathFromQString(canonical), &cancelRequested_,
                    [this](std::size_t completed, std::size_t total) {
                        QMetaObject::invokeMethod(this, [this, completed, total] {
                            if (progress_) {
                                progress_->setRange(0, static_cast<int>(total));
                                progress_->setValue(static_cast<int>(completed));
                            }
                            if (statusLabel_) {
                                statusLabel_->setText(QString("Рендеринг · %1 / %2 WAV-файлов завершено")
                                    .arg(static_cast<qulonglong>(completed))
                                    .arg(static_cast<qulonglong>(total)));
                            }
                        }, Qt::QueuedConnection);
                    }
                );
            } catch (const std::exception& exception) {
                result.error = std::string("Необработанная ошибка рендеринга: ") + exception.what();
            } catch (...) {
                result.error = "Неизвестная ошибка рендеринга.";
            }
            QStringList files;
            QStringList midiFiles;
            for (const auto& file : result.files) files.push_back(pathToQString(file));
            for (const auto& file : result.midiFiles) midiFiles.push_back(pathToQString(file));
            const QString error = QString::fromUtf8(result.error.c_str());
            const auto cadence = result.cadence;
            const bool cancelled = result.cancelled;
            const auto completedFiles = result.completedFiles;
            const auto totalFiles = result.totalFiles;
            QMetaObject::invokeMethod(this, [this, files, midiFiles, error, p, cadence,
                                             cancelled, completedFiles, totalFiles] {
            if (worker_.joinable()) worker_.join();
            setBusy(false);
            if (cancelled) {
                statusLabel_->setText(QString("Генерация отменена · %1 / %2 WAV-файлов успело завершиться; частичный пакет удалён.")
                    .arg(static_cast<qulonglong>(completedFiles))
                    .arg(static_cast<qulonglong>(totalFiles)));
                appendLog("CANCELLED  partial WAV/MIDI outputs from this pack were removed");
                openFolderButton_->setEnabled(false);
                return;
            }
            if (!error.isEmpty()) {
                statusLabel_->setText("Ошибка экспорта — подробности в журнале.");
                appendLog("ERROR  " + error);
                QMessageBox::critical(this, "Ошибка генерации", error);
                return;
            }
            progress_->setValue(progress_->maximum());
            for (const auto& path : files) {
                auto* item = new QListWidgetItem(QFileInfo(path).fileName(), filesList_);
                item->setData(Qt::UserRole, path);
            }
            for (const auto& path : midiFiles) {
                auto* item = new QListWidgetItem(QFileInfo(path).fileName() + "  ·  MIDI", filesList_);
                item->setData(Qt::UserRole, path);
            }
            const QString manifest = QDir(lastOutputDirectory_).filePath("ventusample_manifest.json");
            auto* manifestItem = new QListWidgetItem(QFileInfo(manifest).fileName(), filesList_);
            manifestItem->setData(Qt::UserRole, manifest);
            double cadenceTotal = 0.0;
            int cadenceCount = 0;
            for (const auto& report : cadence) {
                if (report.valid && report.analyzed) {
                    cadenceTotal += report.gridAccuracyPercent;
                    ++cadenceCount;
                }
            }
            const QString cadenceLabel = cadenceCount > 0
                ? QString("grid %1%").arg(cadenceTotal / cadenceCount, 0, 'f', 1)
                : QString("grid n/a");
            const QString formatLabel = p.exportSampleFormat == ventu::WavSampleFormat::Pcm16
                ? QStringLiteral("PCM16")
                : p.exportSampleFormat == ventu::WavSampleFormat::Pcm24
                    ? QStringLiteral("PCM24") : QStringLiteral("Float32");
            summaryLabel_->setText(QString("Создано файлов: %1 WAV + %2 MIDI + manifest · %3 BPM · %4 · %5 / %6 · seed %7 · %8 · %9")
                .arg(files.size()).arg(midiFiles.size()).arg(p.bpm).arg(q(ventu::toString(p.style)))
                .arg(keyBox_->currentText(), q(ventu::toString(p.scale))).arg(p.seed).arg(cadenceLabel).arg(formatLabel));
            appendLog(QString("QMR CADENCE  %1 analyzed loop exports · %2")
                .arg(cadenceCount).arg(cadenceLabel));
            statusLabel_->setText(QString("Готово · %1 WAV и %2 MIDI сохранено локально.")
                .arg(files.size()).arg(midiFiles.size()));
            appendLog(QString("DONE  %1 WAV + %2 MIDI + ventusample_manifest.json")
                .arg(files.size()).arg(midiFiles.size()));
                openFolderButton_->setEnabled(true);
            }, Qt::QueuedConnection);
        });
    } catch (const std::exception& exception) {
        setBusy(false);
        const QString message = QString::fromUtf8(exception.what());
        appendLog("THREAD ERROR  " + message);
        QMessageBox::critical(this, "Не удалось запустить генератор", message);
    }
}


void MainWindow::startCompositionRework() {
    if (worker_.joinable()) worker_.join();

    const auto p = parameters();
    ventu::CompositionReworkOptions options;
    options.style = p.style;
    options.scale = p.scale;
    options.bpm = p.bpm;
    options.bars = p.bars <= 4 ? 4 : (p.bars <= 8 ? 8 : 16);
    options.sampleRate = std::clamp(p.sampleRate, 22050, 48000);
    options.rootNote = p.rootNote;
    options.swingPercent = std::clamp(p.swingPercent, 50, 68);
    options.energyPercent = std::clamp(p.densityPercent, 35, 110);
    options.sourceBlendPercent = p.sourceMixPercent;
    options.sourcePitchSemitones = p.sourcePitchSemitones;
    options.seed = static_cast<std::uint32_t>(std::max(0, p.seed));

    std::optional<ventu::AudioBuffer> sourceAudio;
    const QString sourcePathText = sourceSamplePath_->text().trimmed();
    if (!sourcePathText.isEmpty()) {
        std::string sourceError;
        auto loaded = ventu::loadWave(pathFromQString(sourcePathText), sourceError);
        if (!sourceError.empty()) {
            QMessageBox::warning(this, "Не удалось прочитать исходный WAV", q(sourceError));
            return;
        }
        sourceAudio = std::move(loaded);
    }

    const auto issue = ventu::validateCompositionRework(
        options, sourceAudio ? &*sourceAudio : nullptr);
    if (!issue.empty()) {
        QMessageBox::warning(this, "Проверь параметры композиции", q(issue));
        return;
    }

    const QString parentText = outputPath_->text().trimmed();
    if (parentText.isEmpty()) {
        QMessageBox::warning(this, "Нет папки экспорта",
            "Сначала выбери папку, в которую Ventu сохранит композицию и отдельные стемы.");
        return;
    }

    const QString parentPath = QDir::cleanPath(parentText);
    const QString folderBase = QString("CompositionRework_%1BPM_%2")
        .arg(options.bpm).arg(options.seed);
    std::filesystem::path targetDirectory = pathFromQString(parentPath) /
        pathFromQString(folderBase);
    for (int suffix = 1; std::filesystem::exists(targetDirectory) && suffix < 10000; ++suffix) {
        const QString candidate = folderBase + "_" + QString::number(suffix);
        targetDirectory = pathFromQString(parentPath) / pathFromQString(candidate);
    }
    if (std::filesystem::exists(targetDirectory)) {
        QMessageBox::warning(this, "Папка занята",
            "Не удалось подобрать свободное имя для папки Composition Rework.");
        return;
    }

    const QString targetPath = pathToQString(targetDirectory);
    const QString keyLabel = keyBox_->currentText();
    const QString scaleLabel = q(ventu::toString(p.scale));
    const bool exportMidi = p.exportMidi;
    const auto exportFormat = p.exportSampleFormat;
    const bool exportDither = p.tpdfDither;
    const auto exportSeed = static_cast<std::uint32_t>(std::max(0, p.seed));

    const auto reply = QMessageBox::question(this, "Composition Rework",
        QString("Создать цельный %1-тактовый фрагмент · %2 BPM · %3 · %4?\n\n"
                "Ventu напечатает общий WAV, отдельные стемы и секционную карту в:\n%5")
            .arg(options.bars).arg(options.bpm).arg(keyLabel, scaleLabel).arg(targetPath),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Yes);
    if (reply != QMessageBox::Yes) return;

    saveSettings();
    filesList_->clear();
    lastOutputDirectory_ = targetPath;
    openFolderButton_->setEnabled(false);
    setBusy(true);
    appendLog(QString("COMPOSITION REWORK START  %1 bars · %2 BPM · %3 · %4 · seed %5")
        .arg(options.bars).arg(options.bpm).arg(keyLabel, scaleLabel).arg(options.seed));
    appendLog(sourceAudio
        ? "SOURCE  imported WAV will be phrase-sliced, reordered and blended with new harmony."
        : "SOURCE  no imported WAV; the composition will be synthesized from the selected key and style.");

    try {
        worker_ = std::thread([this, options, targetDirectory, targetPath,
                               sourceAudio = std::move(sourceAudio), exportMidi,
                               keyLabel, scaleLabel, exportFormat, exportDither, exportSeed] {
            QStringList exportedPaths;
            QString errorText;
            int stemCount = 0;
            try {
                const ventu::AudioBuffer* source = sourceAudio ? &*sourceAudio : nullptr;
                auto result = ventu::renderCompositionRework(options, source);
                if (!result) {
                    errorText = q(result.error);
                } else {
                    std::error_code directoryError;
                    std::filesystem::create_directories(targetDirectory, directoryError);
                    if (directoryError) {
                        errorText = q(directoryError.message());
                    }

                    std::string writeError;
                    const auto writeAudio = [&](const std::filesystem::path& path,
                                                const ventu::AudioBuffer& audio,
                                                std::size_t ordinal) {
                        auto wavOptions = ventu::maximumFidelityWavExportOptions();
                        wavOptions.sampleFormat = exportFormat;
                        wavOptions.tpdfDither = exportDither &&
                            exportFormat != ventu::WavSampleFormat::Float32;
                        wavOptions.ditherSeed = ventu::deriveSeed(
                            exportSeed, static_cast<int>(ordinal), ventu::SeedDomain::Noise);
                        return ventu::writeWave(path, audio, writeError, wavOptions);
                    };
                    if (errorText.isEmpty()) {
                        const auto mixPath = targetDirectory / "composition_rework.wav";
                        if (!writeAudio(mixPath, result.mix, 0u)) {
                            errorText = q(writeError);
                        } else {
                            exportedPaths.push_back(pathToQString(mixPath));
                        }
                    }

                    if (errorText.isEmpty()) {
                        std::size_t stemOrdinal = 1u;
                        for (const auto& stem : result.stems) {
                            std::string fileStem = stem.name;
                            std::replace(fileStem.begin(), fileStem.end(), ' ', '_');
                            const auto stemPath = targetDirectory / (fileStem + ".wav");
                            writeError.clear();
                            if (!writeAudio(stemPath, stem.audio, stemOrdinal++)) {
                                errorText = q(writeError);
                                break;
                            }
                            exportedPaths.push_back(pathToQString(stemPath));
                            ++stemCount;
                        }
                    }

                    if (errorText.isEmpty() && exportMidi) {
                        const auto midiPath = targetDirectory / "composition_rework.mid";
                        writeError.clear();
                        if (!ventu::writeMidi(midiPath, result.mix, options.bpm, writeError)) {
                            errorText = q(writeError);
                        } else {
                            exportedPaths.push_back(pathToQString(midiPath));
                        }
                    }

                    if (errorText.isEmpty()) {
                        const auto manifestPath = targetDirectory / "composition_rework_manifest.json";
                        std::ofstream manifest(manifestPath, std::ios::binary | std::ios::trunc);
                        if (!manifest) {
                            errorText = "Не удалось создать composition_rework_manifest.json";
                        } else {
                            const char* audioFormatName =
                                exportFormat == ventu::WavSampleFormat::Float32 ? "wav_ieee_float32_stereo" :
                                exportFormat == ventu::WavSampleFormat::Pcm24 ? "wav_pcm24_stereo" :
                                                                              "wav_pcm16_stereo";
                            manifest << "{\n"
                                     << "  \"schema\": \"ventusample.composition-rework.v1\",\n"
                                     << "  \"engine\": \"composition-rework-cpp20-v1\",\n"
                                     << "  \"audio_format\": \"" << audioFormatName << "\",\n"
                                     << "  \"tempo_bpm\": " << options.bpm << ",\n"
                                     << "  \"bars\": " << options.bars << ",\n"
                                     << "  \"sample_rate\": " << options.sampleRate << ",\n"
                                     << "  \"seed\": " << options.seed << ",\n"
                                     << "  \"key\": \"" << keyLabel.toUtf8().constData() << "\",\n"
                                     << "  \"scale\": \"" << scaleLabel.toUtf8().constData() << "\",\n"
                                     << "  \"source_reworked\": " << (source != nullptr ? "true" : "false") << ",\n"
                                     << "  \"stems\": [";
                            for (std::size_t index = 0u; index < result.stems.size(); ++index) {
                                if (index != 0u) manifest << ", ";
                                manifest << "\"" << result.stems[index].name << "\"";
                            }
                            manifest << "],\n  \"arrangement\": [";
                            for (std::size_t index = 0u; index < result.arrangement.size(); ++index) {
                                const auto& block = result.arrangement[index];
                                if (index != 0u) manifest << ", ";
                                manifest << "{\"section\": \"" << block.label
                                         << "\", \"first_bar\": " << block.firstBar
                                         << ", \"bar_count\": " << block.barCount
                                         << ", \"energy_percent\": " << block.energyPercent << "}";
                            }
                            manifest << "]\n}\n";
                            manifest.close();
                            if (!manifest) {
                                errorText = "Ошибка записи composition_rework_manifest.json";
                            } else {
                                exportedPaths.push_back(pathToQString(manifestPath));
                            }
                        }
                    }
                }
            } catch (const std::exception& exception) {
                errorText = QString::fromUtf8(exception.what());
            } catch (...) {
                errorText = "Неизвестная ошибка Composition Rework.";
            }

            if (!errorText.isEmpty()) {
                std::error_code cleanupError;
                std::filesystem::remove_all(targetDirectory, cleanupError);
                exportedPaths.clear();
            }

            QMetaObject::invokeMethod(this,
                [this, exportedPaths, errorText, targetPath, options,
                 stemCount, keyLabel, scaleLabel] {
                    if (worker_.joinable()) worker_.join();
                    setBusy(false);
                    if (!errorText.isEmpty()) {
                        statusLabel_->setText("Composition Rework завершился с ошибкой.");
                        appendLog("COMPOSITION REWORK ERROR  " + errorText);
                        QMessageBox::critical(this, "Ошибка Composition Rework", errorText);
                        return;
                    }
                    for (const auto& path : exportedPaths) {
                        auto* item = new QListWidgetItem(QFileInfo(path).fileName(), filesList_);
                        item->setData(Qt::UserRole, path);
                    }
                    summaryLabel_->setText(QString(
                        "Composition Rework · %1 тактов · %2 BPM · %3 · %4 · %5 отдельных стемов · seed %6")
                        .arg(options.bars).arg(options.bpm).arg(keyLabel, scaleLabel)
                        .arg(stemCount).arg(options.seed));
                    statusLabel_->setText(QString("Готово · общий WAV, %1 стемов и карта композиции сохранены.")
                        .arg(stemCount));
                    appendLog(QString("COMPOSITION REWORK DONE  %1 WAV stems · mix · arrangement manifest")
                        .arg(stemCount));
                    openFolderButton_->setEnabled(true);
                    lastOutputDirectory_ = targetPath;
                    tabs_->setCurrentIndex(0);
                }, Qt::QueuedConnection);
        });
    } catch (const std::exception& exception) {
        setBusy(false);
        const QString message = QString::fromUtf8(exception.what());
        appendLog("COMPOSITION REWORK THREAD ERROR  " + message);
        QMessageBox::critical(this, "Не удалось запустить Composition Rework", message);
    }
}

void MainWindow::updateResponsiveLayout() {
    const int windowWidth = centralWidget()
        ? centralWidget()->width()
        : width();

    const int activeTab = tabs_ ? tabs_->currentIndex() : -1;
    const bool focusedWorkspace = activeTab == workstationTabIndex_
#ifdef VENTU_HAS_DAW_STUDIO
        || activeTab == dawTabIndex_
#endif
        ;

    // The inspector is a wide-screen aid, not a permanent tax on laptop layouts.
    const int inspectorWidth = std::clamp(windowWidth / 8, 220, 260);
    const bool showInspector = windowWidth >= 1680 && !focusedWorkspace;
    if (inspectorPanel_) inspectorPanel_->setVisible(showInspector);
    if (workspaceSplitter_) {
        workspaceSplitter_->setSizes({
            std::max(1, windowWidth - (showInspector ? inspectorWidth : 0)),
            showInspector ? inspectorWidth : 0
        });
    }

    const int workspaceWidth = std::max(
        1, windowWidth - (showInspector ? inspectorWidth : 0));
    const bool stackParameterCards = workspaceWidth < 1120;
    const bool stackBottomCards = workspaceWidth < 1180;
    const bool compactControls = workspaceWidth < 960;
    const bool compactSourceForm = workspaceWidth < 1120;
    const bool narrowControls = workspaceWidth < 760;
    const bool compactToolbar = workspaceWidth < 820;

    const auto setDirection = [](QBoxLayout* layout, bool vertical) {
        if (!layout) return;
        layout->setDirection(vertical ? QBoxLayout::TopToBottom
                                      : QBoxLayout::LeftToRight);
    };

    setDirection(responsiveUpperLayout_, stackParameterCards);
    setDirection(responsiveDetailLayout_, stackParameterCards);
    setDirection(responsiveBottomLayout_, stackBottomCards);
    setDirection(responsiveQuickActionsLayout_, compactToolbar);
    setDirection(responsiveExportPathLayout_, narrowControls);
    setDirection(responsiveExportActionsLayout_, narrowControls);

    if (responsiveUpperLayout_) {
        responsiveUpperLayout_->setStretch(0, stackParameterCards ? 0 : 3);
        responsiveUpperLayout_->setStretch(1, stackParameterCards ? 0 : 2);
    }
    if (responsiveDetailLayout_) {
        responsiveDetailLayout_->setStretch(0, 1);
        responsiveDetailLayout_->setStretch(1, 1);
    }
    if (responsiveBottomLayout_) {
        responsiveBottomLayout_->setStretch(0, 1);
        responsiveBottomLayout_->setStretch(1, stackBottomCards ? 0 : 2);
    }

    if (responsiveRootLayout_) {
        const int inset = narrowControls ? 6 : compactControls ? 8 : 12;
        responsiveRootLayout_->setContentsMargins(inset, inset, inset, inset);
        responsiveRootLayout_->setSpacing(compactControls ? 9 : 14);
    }
    if (responsiveQuickActionsLayout_)
        responsiveQuickActionsLayout_->setSpacing(compactToolbar ? 6 : 8);

    // Reflow the source form itself: a five-column desktop form becomes a
    // readable three-column form on compact laptops instead of crushing sliders.
    if (sourceGrid_) {
        const QList<QWidget*> sourceControls{
            sourceSamplePath_, sourceBrowseButton_,
            sourceMixLabel_, sourceMixSlider_, sourceMixValue_,
            sourcePitchLabel_, sourcePitchSpin_,
            sourceChopLabel_, sourceChopGridBox_,
            analyzeReferenceButton_, applyReferenceButton_,
            referenceInfluenceLabel_, referenceInfluenceSlider_,
            referenceInfluenceValue_, referenceAnalysisLabel_
        };
        for (QWidget* control : sourceControls)
            if (control) sourceGrid_->removeWidget(control);

        if (compactSourceForm) {
            sourceGrid_->addWidget(sourceSamplePath_, 0, 0, 1, 2);
            sourceGrid_->addWidget(sourceBrowseButton_, 0, 2);
            sourceGrid_->addWidget(sourceMixLabel_, 1, 0);
            sourceGrid_->addWidget(sourceMixSlider_, 1, 1);
            sourceGrid_->addWidget(sourceMixValue_, 1, 2);
            sourceGrid_->addWidget(sourcePitchLabel_, 2, 0);
            sourceGrid_->addWidget(sourcePitchSpin_, 2, 1, 1, 2);
            sourceGrid_->addWidget(sourceChopLabel_, 3, 0);
            sourceGrid_->addWidget(sourceChopGridBox_, 3, 1);
            sourceGrid_->addWidget(analyzeReferenceButton_, 3, 2);
            sourceGrid_->addWidget(referenceInfluenceLabel_, 4, 0);
            sourceGrid_->addWidget(referenceInfluenceSlider_, 4, 1);
            sourceGrid_->addWidget(referenceInfluenceValue_, 4, 2);
            sourceGrid_->addWidget(applyReferenceButton_, 5, 0);
            sourceGrid_->addWidget(referenceAnalysisLabel_, 5, 1, 1, 2);
            sourceGrid_->setColumnStretch(0, 1);
            sourceGrid_->setColumnStretch(1, 2);
            sourceGrid_->setColumnStretch(2, 1);
            sourceGrid_->setColumnStretch(3, 0);
            sourceGrid_->setColumnStretch(4, 0);
        } else {
            sourceGrid_->addWidget(sourceSamplePath_, 0, 0, 1, 3);
            sourceGrid_->addWidget(sourceBrowseButton_, 0, 3);
            sourceGrid_->addWidget(sourceMixLabel_, 1, 0);
            sourceGrid_->addWidget(sourceMixSlider_, 1, 1);
            sourceGrid_->addWidget(sourceMixValue_, 1, 2);
            sourceGrid_->addWidget(sourcePitchLabel_, 1, 3);
            sourceGrid_->addWidget(sourcePitchSpin_, 1, 4);
            sourceGrid_->addWidget(sourceChopLabel_, 2, 0);
            sourceGrid_->addWidget(sourceChopGridBox_, 2, 1, 1, 2);
            sourceGrid_->addWidget(analyzeReferenceButton_, 2, 3);
            sourceGrid_->addWidget(applyReferenceButton_, 2, 4);
            sourceGrid_->addWidget(referenceInfluenceLabel_, 3, 0);
            sourceGrid_->addWidget(referenceInfluenceSlider_, 3, 1);
            sourceGrid_->addWidget(referenceInfluenceValue_, 3, 2);
            sourceGrid_->addWidget(referenceAnalysisLabel_, 3, 3, 1, 2);
            for (int column = 0; column < 5; ++column)
                sourceGrid_->setColumnStretch(column, column == 1 ? 2 : 1);
        }
    }

    // Decorative identity yields space to useful controls on laptop displays.
    if (brandSubtitle_) brandSubtitle_->setVisible(!compactControls);
    if (signalGraphic_) signalGraphic_->setVisible(!compactControls);
    if (draperyBanner_) draperyBanner_->setVisible(!compactControls);
    if (heroBadge_) heroBadge_->setVisible(!compactControls);
}

void MainWindow::fitToScreen(QScreen* screen) {
    if (!screen) return;

    const QRect available = screen->availableGeometry();
    if (available.width() <= 0 || available.height() <= 0) return;

    const QRect currentFrame = frameGeometry();
    if (currentFrame.width() > available.width()
        || currentFrame.height() > available.height()) {
        resize(fitLandscapeWindow(size(), screen));
    }

    const QRect resizedFrame = frameGeometry();
    if (!available.contains(resizedFrame)) {
        const int maxX = std::max(available.left(),
            available.right() - resizedFrame.width() + 1);
        const int maxY = std::max(available.top(),
            available.bottom() - resizedFrame.height() + 1);
        move(std::clamp(resizedFrame.left(), available.left(), maxX),
             std::clamp(resizedFrame.top(), available.top(), maxY));
    }

    updateResponsiveLayout();
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    updateResponsiveLayout();
}

void MainWindow::showEvent(QShowEvent* event) {
    QMainWindow::showEvent(event);

    if (!screenChangeConnected_ && windowHandle()) {
        connect(windowHandle(), &QWindow::screenChanged,
                this, &MainWindow::fitToScreen);
        screenChangeConnected_ = true;
    }

    updateResponsiveLayout();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveSettings();
    cancelRequested_.store(true, std::memory_order_relaxed);
    if (worker_.joinable()) worker_.join();
    event->accept();
}
