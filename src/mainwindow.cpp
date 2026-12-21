#include "mainwindow.hpp"
#include "quantum_audio_lab.hpp"
#include "ui_ux.hpp"
#include "mora_theme.hpp"
#include "budget_planner_dialog.hpp"
#include "midi_export.hpp"
#include "arrangement_project.hpp"
#include "cineforge_dialog.hpp"
#include "stochastic_dialog.hpp"
#include "audio_suite_dialog.hpp"
#if defined(VENTU_HAS_QT_MULTIMEDIA)
#include "audio_player_dialog.hpp"
#endif
#include "material_widgets.hpp"

#include <QApplication>
#include <QColor>
#include <QGuiApplication>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QCheckBox>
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
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QInputDialog>
#include <QKeySequence>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScreen>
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
#include <algorithm>

namespace {
QString q(const std::string& value) { return QString::fromUtf8(value.c_str()); }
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
QStringList timbreNames() { return {"Keys", "Bell", "Pluck", "Organ", "Brass", "Strings"}; }
QStringList keyNames() { return {"C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"}; }
QStringList rateNames() { return {"22050", "44100", "48000", "96000"}; }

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
    const auto theme = themeId == QStringLiteral("lobster")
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
    setMinimumSize(960, 540);
    const QScreen* screen = QGuiApplication::primaryScreen();
    const QRect available = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);
    const int heightLimit = std::min(available.height() * 92 / 100, 1440);
    const int windowWidth = std::min({
        available.width() * 94 / 100,
        2560,
        heightLimit * 16 / 9
    });
    const int windowHeight = windowWidth * 9 / 16;
    resize(windowWidth, windowHeight);
    move(available.center() - rect().center());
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
    if (worker_.joinable()) worker_.join();
}

void MainWindow::addChoice(QComboBox* combo, const QStringList& labels, int selected,
                           const QString& accessibleName) {
    combo->addItems(labels);
    const int lastIndex = labels.isEmpty() ? 0 : static_cast<int>(labels.size()) - 1;
    combo->setCurrentIndex(std::clamp(selected, 0, lastIndex));
    combo->setMinimumHeight(40);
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
    slider->setMinimumHeight(40);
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

void MainWindow::buildUi() {
    auto* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction("Выбрать папку экспорта…", this, [this] {
        const QString directory = QFileDialog::getExistingDirectory(
            this, "Папка экспорта", outputPath_ ? outputPath_->text() : QString());
        if (!directory.isEmpty() && outputPath_) outputPath_->setText(directory);
    });
    fileMenu->addAction("Экспортировать MIDI…", this, &MainWindow::exportMidi);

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

    auto* viewMenu = menuBar()->addMenu("Вид и навигация");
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

    auto* analysisMenu = menuBar()->addMenu("Диагностика и анализ");
    analysisMenu->addAction("Открыть DSP Lab…", this, [this] {
        ventu::showQuantumAudioLab(this);
    });
    analysisMenu->addAction("Очистить журнал", this, [this] {
        if (log_) log_->clear();
    });

    auto* toolsMenu = menuBar()->addMenu("Инструменты и автоматизация");
    toolsMenu->addAction("Планировщик бюджета…", this, [this] {
        ventu::showBudgetPlanner(this);
    });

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
            "Audio files (*.wav *.aif *.aiff *.flac *.mp3 *.ogg);;All files (*.*)");
        if (!source.isEmpty() && sourceSamplePath_) sourceSamplePath_->setText(source);
    });
    ioMenu->addAction("Выбрать папку экспорта…", this, [this] {
        const QString directory = QFileDialog::getExistingDirectory(
            this, "Папка экспорта", outputPath_ ? outputPath_->text() : QString());
        if (!directory.isEmpty() && outputPath_) outputPath_->setText(directory);
    });

    auto* profileMenu = menuBar()->addMenu("Профиль и окружения");
    profileMenu->addAction("Сохранить профиль…", this, &MainWindow::savePreset);
    profileMenu->addAction("Загрузить профиль…", this, &MainWindow::loadPreset);
    profileMenu->addSeparator();
    profileMenu->addAction("Сохранить текущую конфигурацию как A", this, &MainWindow::capturePresetA);
    profileMenu->addAction("Сохранить текущую конфигурацию как B", this, &MainWindow::capturePresetB);
    profileMenu->addAction("Переключить профиль A / B", this, &MainWindow::switchPresetSlots);

    auto* objectMenu = menuBar()->addMenu("Параметры объекта");
    objectMenu->addAction("Темп / BPM", this, [this] { if (bpmSpin_) bpmSpin_->setFocus(); });
    objectMenu->addAction("Длина / такты", this, [this] { if (barsSpin_) barsSpin_->setFocus(); });
    objectMenu->addAction("Количество вариаций", this, [this] { if (variationsSpin_) variationsSpin_->setFocus(); });
    objectMenu->addAction("Seed генерации", this, [this] { if (seedSpin_) seedSpin_->setFocus(); });

    auto* settingsMenu = menuBar()->addMenu("Настройка");
    settingsMenu->addAction("Цветовая схема…", this, [this] {
        if (themeBox_) themeBox_->showPopup();
    });
    settingsMenu->addAction("Настройки движения…", this, &MainWindow::showMotionSettings);
    settingsMenu->addSeparator();
    settingsMenu->addAction("Сохранить настройки", this, &MainWindow::saveSettings);
    settingsMenu->addAction("Восстановить настройки", this, [this] {
        loadSettings();
        applyTheme();
    });

    auto* extensionsMenu = menuBar()->addMenu("Расширения и ресурсы");
    extensionsMenu->addAction("Менеджер плагинов…", this, [this] { showPlugins(); });
    extensionsMenu->addAction("CineForge Stem Engine…", this, [this] {
        CineForgeDialog dialog(this);
        dialog.exec();
    });
    extensionsMenu->addAction("Stochastic Routing Meta-Host…", this, [this] {
        StochasticDialog dialog(this);
        dialog.exec();
    });
    extensionsMenu->addAction("Ventu Audio Suite — 66 DSP эффектов…", this, [this] {
        AudioSuiteDialog dialog(this);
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
    root->setContentsMargins(30, 24, 30, 24);
    root->setSpacing(12);

    auto* brandStripe = new QWidget(central);
    brandStripe->setObjectName("brandStripe");
    brandStripe->setFixedHeight(5);
    auto* brandStripeLayout = new QHBoxLayout(brandStripe);
    brandStripeLayout->setContentsMargins(0, 0, 0, 0);
    brandStripeLayout->setSpacing(0);
    for (const QString& color : {
             QStringLiteral("#0A0809"),
             QStringLiteral("#200C0C"),
             QStringLiteral("#560E11"),
             QStringLiteral("#E95D5B"),
             QStringLiteral("#443D3E")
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
    const QString sectionFont = brandFont;
    auto* title = new QLabel("VENTUSAMPLE");
    title->setFont(QFont(brandFont, 18, QFont::DemiBold));
    title->setObjectName("brandTitle");
    auto* subtitle = new QLabel("CINEFORGE  /  HOLLYWOOD STEMS  /  OFFLINE DSP STUDIO");
    subtitle->setObjectName("brandSubtitle");
    brand->addWidget(title);
    brand->addWidget(subtitle);
    header->addLayout(brand);
    header->addStretch();
    themeBox_ = new QComboBox();
    themeBox_->addItem("VentuSample · Lobster Noir", "lobster");
    themeBox_->addItem("Mora · янтарная", "mora");
    themeBox_->addItem("Imperial Noir · золотая", "imperial");
    themeBox_->addItem("Светлая", "light");
    themeBox_->addItem("Тёмная", "dark");
    themeBox_->setAccessibleName("Цветовая схема");
    themeBox_->setMinimumHeight(40);
    header->addWidget(themeBox_, 0, Qt::AlignVCenter);
    beatIndicator_ = new QLabel("● BPM SYNC");
    beatIndicator_->setObjectName("beatIndicator");
    beatIndicator_->setVisible(false);
    header->addWidget(beatIndicator_, 0, Qt::AlignVCenter);
    root->addLayout(header);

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
    auto* badge = new QLabel("ЛОКАЛЬНО  •  WAV PCM16  •  ПОВТОРЯЕМОЕ ЗЕРНО");
    badge->setObjectName("statusPill");
    badge->setAlignment(Qt::AlignCenter);
    hero->addWidget(badge, 0, Qt::AlignVCenter);
    root->addLayout(hero);

    auto* tabs = new QTabWidget();
    auto* studio = new QWidget();
    auto* studioLayout = new QVBoxLayout(studio);
    studioLayout->setContentsMargins(4, 10, 4, 4);

    auto* upper = new QHBoxLayout();
    upper->setSpacing(12);
    auto* musicalGrid = new QGridLayout();
    musicalGrid->setHorizontalSpacing(14);
    musicalGrid->setVerticalSpacing(10);
    styleBox_ = new QComboBox(); addChoice(styleBox_, styleNames(), 1, "Стиль генерации");
    targetBox_ = new QComboBox(); addChoice(targetBox_, targetNames(), 0, "Тип создаваемого материала");
    keyBox_ = new QComboBox(); addChoice(keyBox_, keyNames(), 0, "Тональность");
    scaleBox_ = new QComboBox(); addChoice(scaleBox_, scaleNames(), 0, "Музыкальный лад");
    samplerBox_ = new QComboBox(); addChoice(samplerBox_, samplerNames(), 2, "Профиль семплера");
    timbreBox_ = new QComboBox(); addChoice(timbreBox_, timbreNames(), 0, "Тембр");
    rateBox_ = new QComboBox(); addChoice(rateBox_, rateNames(), 1, "Частота дискретизации");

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

    upper->addWidget(makeCard("01  /  ЗВУКОВОЙ ПРОФИЛЬ", musicalGrid), 3);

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
    addSpin(0, 0, "ТЕМП", bpmSpin_);
    addSpin(0, 1, "ДЛИНА", barsSpin_);
    addSpin(1, 0, "ВАРИАЦИИ", variationsSpin_);
    addSpin(1, 1, "ЗЕРНО ВАРИАЦИИ", seedSpin_);
    addSpin(2, 0, "СМЕЩЕНИЕ МАЛОГО БАРАБАНА", snareOffsetSpin_);
    addSpin(2, 1, "КОЭФФИЦИЕНТ СЖАТИЯ ШИНЫ", ratioSpin_);
    upper->addWidget(makeCard("02  /  СЕТКА И СТРУКТУРА", structureGrid), 2);
    studioLayout->addLayout(upper);

    auto* detailRow = new QHBoxLayout();
    detailRow->setSpacing(12);
    auto* motionGrid = new QGridLayout();
    motionGrid->setVerticalSpacing(4);
    swingSlider_ = addSliderRow(motionGrid, 0, "Свинг", 50, 68, 58, &swingValue_);
    densitySlider_ = addSliderRow(motionGrid, 1, "Плотность", 0, 100, 64, &densityValue_);
    gritSlider_ = addSliderRow(motionGrid, 2, "Зернистость сэмплера", 0, 100, 22, &gritValue_);
    saturationSlider_ = addSliderRow(motionGrid, 3, "Сатурация", 0, 100, 24, &saturationValue_);
    stereoSlider_ = addSliderRow(motionGrid, 4, "Стерео", 0, 100, 72, &stereoValue_);
    detailRow->addWidget(makeCard("03  /  РИТМ И ФАКТУРА", motionGrid), 1);

    auto* filterGrid = new QGridLayout();
    filterGrid->setVerticalSpacing(4);
    hpSlider_ = addSliderRow(filterGrid, 0, "Верхний фильтр", 20, 300, 32, &hpValue_);
    lpSlider_ = addSliderRow(filterGrid, 1, "Нижний фильтр", 2000, 20000, 18000, &lpValue_);
    tripletCheck_ = new ventu::ui_materials::MaterialToggle("Тройные роллы хэтов"); tripletCheck_->setChecked(true);
    humanizeCheck_ = new ventu::ui_materials::MaterialToggle("Микрогуманизация ±2 мс"); humanizeCheck_->setChecked(true);
    dustCheck_ = new ventu::ui_materials::MaterialToggle("Виниловая фактура / шум транзиентов"); dustCheck_->setChecked(false);
    stochasticCheck_ = new ventu::ui_materials::MaterialToggle("Включить стохастическую цепь эффектов");
    stochasticCheck_->setToolTip("Меняет DSP-цепочку при офлайн-экспорте WAV. Realtime-аудиопоток не используется.");
    stochasticIntensitySlider_ = addSliderRow(filterGrid, 6, "Интенсивность стохастики", 0, 100, 45, &stochasticIntensityValue_);
    tpdfDitherCheck_ = new ventu::ui_materials::MaterialToggle("TPDF-дизеринг при PCM16-экспорте");
    tpdfDitherCheck_->setToolTip("Опциональный детерминированный шум квантования. Seed записывается в manifest.");
    midiExportCheck_ = new ventu::ui_materials::MaterialToggle("Экспортировать MIDI-события вместе с WAV");
    midiExportCheck_->setToolTip("Создаёт стандартный MIDI-файл из тех же детерминированных нот и ударных событий, что использовались при генерации аудио.");
    normalizePeakCheck_ = new ventu::ui_materials::MaterialToggle("Нормализовать пиковый уровень при экспорте");
    targetPeakSpin_ = new QDoubleSpinBox();
    targetPeakSpin_->setRange(-24.0, -0.3);
    targetPeakSpin_->setDecimals(1);
    targetPeakSpin_->setSingleStep(0.5);
    targetPeakSpin_->setValue(-1.0);
    targetPeakSpin_->setSuffix(" dBFS");
    targetPeakSpin_->setAccessibleName("Целевой пиковый уровень dBFS");
    targetPeakSpin_->setEnabled(false);
    QObject::connect(normalizePeakCheck_, &QCheckBox::toggled,
                     targetPeakSpin_, &QDoubleSpinBox::setEnabled);
    filterGrid->addWidget(tpdfDitherCheck_, 7, 0, 1, 3);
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
            static_cast<int>(effect / 2u), static_cast<int>(effect % 2u));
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
    detailRow->addWidget(makeCard("04  /  ОБРАБОТКА И ДВИЖЕНИЕ", filterGrid), 1);
    studioLayout->addLayout(detailRow);

    auto* quickActions = new QHBoxLayout();
    auto* saveProfileButton = new ventu::ui_materials::MaterialButton("Сохранить профиль");
    auto* loadProfileButton = new ventu::ui_materials::MaterialButton("Загрузить профиль");
    auto* pluginsButton = new ventu::ui_materials::MaterialButton("Менеджер плагинов");
    auto* motionButton = new ventu::ui_materials::MaterialButton("Настройки движения");
    for (auto* button : {saveProfileButton, loadProfileButton, pluginsButton, motionButton}) {
        button->setMinimumHeight(38);
    }
    quickActions->addWidget(saveProfileButton, 1);
    quickActions->addWidget(loadProfileButton, 1);
    quickActions->addWidget(pluginsButton, 1);
    quickActions->addWidget(motionButton, 1);
    studioLayout->addLayout(quickActions);

    auto* sourceGrid = new QGridLayout();
    sourceSamplePath_ = new QLineEdit();
    sourceSamplePath_->setPlaceholderText("Необязательно: исходный PCM16 WAV для chop-нарезки");
    sourceSamplePath_->setAccessibleName("Исходный PCM16 WAV");
    auto* sourceBrowse = new ventu::ui_materials::MaterialButton("Загрузить WAV…");
    sourceMixSlider_ = new ventu::ui_materials::MaterialSlider(Qt::Horizontal);
    sourceMixSlider_->setRange(0, 100);
    sourceMixSlider_->setValue(65);
    sourceMixValue_ = new QLabel("65");
    sourceMixValue_->setObjectName("instrumentReadout");
    sourceMixValue_->setMinimumWidth(35);
    sourcePitchSpin_ = new QSpinBox();
    sourcePitchSpin_->setRange(-12, 12);
    sourcePitchSpin_->setValue(0);
    sourcePitchSpin_->setSuffix(" полутонов");
    sourceGrid->addWidget(sourceSamplePath_, 0, 0, 1, 3);
    sourceGrid->addWidget(sourceBrowse, 0, 3);
    auto* sourceMixLabel = new QLabel("ДОЛЯ ИСХОДНОГО СЭМПЛА");
    sourceMixLabel->setBuddy(sourceMixSlider_);
    sourceMixSlider_->setAccessibleName("Доля исходного сэмпла");
    sourceGrid->addWidget(sourceMixLabel, 1, 0);
    sourceGrid->addWidget(sourceMixSlider_, 1, 1);
    sourceGrid->addWidget(sourceMixValue_, 1, 2);
    auto* sourcePitchLabel = new QLabel("СДВИГ ВЫСОТЫ");
    sourcePitchLabel->setBuddy(sourcePitchSpin_);
    sourcePitchSpin_->setAccessibleName("Сдвиг высоты в полутонах");
    sourceGrid->addWidget(sourcePitchLabel, 1, 3);
    sourceGrid->addWidget(sourcePitchSpin_, 1, 4);
    studioLayout->addWidget(makeCard("05  /  ИСХОДНЫЙ СЭМПЛ ДЛЯ НАРЕЗКИ", sourceGrid));

    auto* exportCardLayout = new QVBoxLayout();
    auto* pathRow = new QHBoxLayout();
    outputPath_ = new QLineEdit();
    outputPath_->setPlaceholderText("Папка экспорта WAV + manifest.json");
    outputPath_->setAccessibleName("Папка экспорта WAV и manifest");
    auto* browseButton = new ventu::ui_materials::MaterialButton("Выбрать папку…");
    pathRow->addWidget(outputPath_, 1);
    pathRow->addWidget(browseButton);
    exportCardLayout->addLayout(pathRow);
    auto* tonalExportHint = new QLabel("Метки тональности и лада попадут в имена WAV и manifest (например, A_Minor или C_Major). У drum-only файлов тональность не указывается.");
    tonalExportHint->setObjectName("mutedText");
    tonalExportHint->setWordWrap(true);
    exportCardLayout->addWidget(tonalExportHint);
    auto* actionRow = new QHBoxLayout();
    generateButton_ = new ventu::ui_materials::MaterialButton("СОЗДАТЬ НАБОР СЭМПЛОВ");
    generateButton_->setObjectName("primaryButton");
    generateButton_->setMinimumHeight(48);
    openFolderButton_ = new ventu::ui_materials::MaterialButton("Открыть папку");
    openFolderButton_->setEnabled(false);
    actionRow->addWidget(generateButton_, 1);
    actionRow->addWidget(openFolderButton_);
    exportCardLayout->addLayout(actionRow);
    progress_ = new QProgressBar();
    progress_->setRange(0, 100);
    progress_->setValue(0);
    progress_->setTextVisible(false);
    progress_->setAccessibleName("Ход генерации аудиопака");
    progress_->setAccessibleDescription("Во время фонового рендеринга процент не имитируется.");
    progress_->setFixedHeight(8);
    exportCardLayout->addWidget(progress_);
    statusLabel_ = new QLabel("Готов к генерации · локальная обработка · без сетевых запросов");
    statusLabel_->setAccessibleName("Состояние генератора");
    statusLabel_->setObjectName("mutedText");
    exportCardLayout->addWidget(statusLabel_);
    studioLayout->addWidget(makeCard("06  /  ЭКСПОРТ И РЕЗУЛЬТАТ", exportCardLayout));

    auto* studioScroll = new QScrollArea();
    studioScroll->setWidgetResizable(true);
    studioScroll->setFrameShape(QFrame::NoFrame);
    studioScroll->setWidget(studio);
    tabs->addTab(studioScroll, "Генератор");

    auto* arrangementTab = new QWidget();
    auto* arrangementLayout = new QVBoxLayout(arrangementTab);
    auto* arrangementIntro = new QLabel(
        "<h2>Offline Arrangement Studio</h2>"
        "<p>Локальный многодорожечный проект: Drums, Bass, Melody и дополнительные аудиодорожки. "
        "Сохраняются клипы, настройки, MIDI, отдельные WAV-стемы и общий master.</p>"
        "<p>Без облачных запросов, подписок и обязательных внешних сервисов.</p>");
    arrangementIntro->setWordWrap(true);
    auto* arrangementCardLayout = new QVBoxLayout();
    arrangementCardLayout->addWidget(arrangementIntro);
    arrangementLayout->addWidget(makeCard("PROJECT ENGINE  /  ЛОКАЛЬНАЯ АРАНЖИРОВКА",
        arrangementCardLayout));

    auto* arrangementActions = new QHBoxLayout();
    auto* createArrangementButton =
        new ventu::ui_materials::MaterialButton("СОЗДАТЬ ПРОЕКТ + STEMS");
    auto* openArrangementButton =
        new ventu::ui_materials::MaterialButton("ОТКРЫТЬ .VSP ПРОЕКТ");
    arrangementActions->addWidget(createArrangementButton, 1);
    arrangementActions->addWidget(openArrangementButton);
    arrangementLayout->addLayout(arrangementActions);

    auto* arrangementStatus = new QLabel("Готово к локальной аранжировке · 32 дорожки максимум");
    arrangementStatus->setObjectName("mutedText");
    arrangementLayout->addWidget(arrangementStatus);
    auto* arrangementTracks = new QListWidget();
    arrangementTracks->setAccessibleName("Дорожки открытого проекта");
    arrangementTracks->setMinimumHeight(220);
    arrangementLayout->addWidget(arrangementTracks, 1);
    auto* arrangementInfo = new QLabel(
        "Экспорт: editable clips / WAV stems / master.wav / arrangement.mid / project.vsp. "
        "Лимиты: 32 дорожки, 64 клипа на дорожку, до 20 млн кадров.");
    arrangementInfo->setObjectName("mutedText");
    arrangementInfo->setWordWrap(true);
    arrangementLayout->addWidget(arrangementInfo);
    tabs->addTab(arrangementTab, "Аранжировка");

    connect(createArrangementButton, &QPushButton::clicked, this,
        [this, createArrangementButton, openArrangementButton, arrangementStatus,
         arrangementTracks] {
            if (!generateButton_->isEnabled()) {
                QMessageBox::information(this, "Аранжировка",
                    "Дождись завершения текущего рендеринга.");
                return;
            }
            if (worker_.joinable()) worker_.join();

            bool accepted = false;
            const QString projectName = QInputDialog::getText(this, "Новый проект",
                "Название проекта:", QLineEdit::Normal, "Ventu Session", &accepted).trimmed();
            if (!accepted || projectName.isEmpty()) return;

            const QString parent = QFileDialog::getExistingDirectory(this,
                "Папка для проекта", QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
            if (parent.isEmpty()) return;

            QString folderName;
            for (const QChar ch : projectName) {
                if (ch.isLetterOrNumber() || ch == '-' || ch == '_') folderName.append(ch);
                else if (folderName.isEmpty() || folderName.back() != '_') folderName.append('_');
                if (folderName.size() >= 56) break;
            }
            while (folderName.endsWith('_')) folderName.chop(1);
            if (folderName.isEmpty()) folderName = "VentuSession";
            folderName += ".vsp";
            const QString destination = QDir(parent).filePath(folderName);
            if (QFileInfo::exists(destination)) {
                QMessageBox::warning(this, "Проект уже существует",
                    "Выбери другое имя или папку. Существующий проект не будет перезаписан.");
                return;
            }

            const ventu::Parameters projectParameters = parameters();
            const std::string projectTitle = projectName.toUtf8().toStdString();
            const auto destinationPath = pathFromQString(QDir::cleanPath(destination));

            saveSettings();
            setBusy(true);
            createArrangementButton->setEnabled(false);
            openArrangementButton->setEnabled(false);
            arrangementTracks->clear();
            arrangementStatus->setText("Создание дорожек и локальный рендеринг…");

            try {
                worker_ = std::thread([this, projectParameters, projectTitle, destinationPath,
                    createArrangementButton, openArrangementButton, arrangementStatus, arrangementTracks] {
                    ventu::arrangement::Project project;
                    ventu::arrangement::PackageReceipt receipt;
                    std::string error;
                    bool success = false;
                    try {
                        success = ventu::arrangement::createBeatProject(
                            projectParameters, projectTitle, project, error);
                        if (success)
                            success = ventu::arrangement::exportProjectPackage(
                                project, destinationPath, receipt, error);
                    } catch (const std::exception& exception) {
                        error = std::string("Project render failed: ") + exception.what();
                    } catch (...) {
                        error = "Unknown project render failure.";
                    }
                    const QString errorText = QString::fromUtf8(error.c_str());
                    const QString projectPath = pathToQString(destinationPath);
                    const QStringList stems = [&receipt] {
                        QStringList paths;
                        for (const auto& path : receipt.stems) paths.push_back(pathToQString(path));
                        return paths;
                    }();
                    QMetaObject::invokeMethod(this,
                        [this, success, errorText, projectPath, stems,
                         createArrangementButton, openArrangementButton,
                         arrangementStatus, arrangementTracks] {
                            if (worker_.joinable()) worker_.join();
                            setBusy(false);
                            createArrangementButton->setEnabled(true);
                            openArrangementButton->setEnabled(true);
                            if (!success) {
                                arrangementStatus->setText("Проект не создан · см. журнал");
                                appendLog("ARRANGEMENT ERROR  " + errorText);
                                QMessageBox::critical(this, "Ошибка проекта", errorText);
                                return;
                            }
                            arrangementTracks->clear();
                            for (const QString& track : {QStringLiteral("Drums"),
                                                          QStringLiteral("Bass"),
                                                          QStringLiteral("Melody")})
                                arrangementTracks->addItem(track + "  ·  generated lane");
                            for (const QString& stem : stems) {
                                const QString name = QFileInfo(stem).fileName();
                                auto* item = new QListWidgetItem(name + "  ·  WAV STEM", filesList_);
                                item->setData(Qt::UserRole, stem);
                            }
                            const QString master = QDir(projectPath).filePath("renders/master.wav");
                            const QString midi = QDir(projectPath).filePath("renders/arrangement.mid");
                            const QString manifest = QDir(projectPath).filePath("project.vsp");
                            for (const QString& path : {master, midi, manifest}) {
                                if (QFileInfo::exists(path)) {
                                    auto* item = new QListWidgetItem(QFileInfo(path).fileName(), filesList_);
                                    item->setData(Qt::UserRole, path);
                                }
                            }
                            lastOutputDirectory_ = projectPath;
                            openFolderButton_->setEnabled(true);
                            arrangementStatus->setText("Проект сохранён локально · 3 дорожки · WAV stems + master + MIDI");
                            summaryLabel_->setText("Многодорожечный проект: Drums / Bass / Melody · " + projectPath);
                            appendLog("ARRANGEMENT READY  " + projectPath);
                        }, Qt::QueuedConnection);
                });
            } catch (const std::exception& exception) {
                setBusy(false);
                createArrangementButton->setEnabled(true);
                openArrangementButton->setEnabled(true);
                arrangementStatus->setText("Не удалось запустить рендеринг");
                QMessageBox::critical(this, "Ошибка проекта", QString::fromUtf8(exception.what()));
            }
        });

    connect(openArrangementButton, &QPushButton::clicked, this,
        [this, createArrangementButton, openArrangementButton,
         arrangementStatus, arrangementTracks] {
            if (!generateButton_->isEnabled()) {
                QMessageBox::information(this, "Аранжировка",
                    "Дождись завершения текущего рендеринга.");
                return;
            }
            if (worker_.joinable()) worker_.join();
            const QString directory = QFileDialog::getExistingDirectory(this,
                "Открыть VentuSample проект", QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
            if (directory.isEmpty()) return;

            const auto projectPath = pathFromQString(QDir::cleanPath(directory));
            setBusy(true);
            createArrangementButton->setEnabled(false);
            openArrangementButton->setEnabled(false);
            arrangementStatus->setText("Проверка манифеста и загрузка локальных клипов…");

            try {
                worker_ = std::thread([this, projectPath, createArrangementButton,
                    openArrangementButton, arrangementStatus, arrangementTracks] {
                    ventu::arrangement::Project project;
                    std::string error;
                    bool success = false;
                    try {
                        success = ventu::arrangement::loadProjectPackage(projectPath, project, error);
                    } catch (const std::exception& exception) {
                        error = std::string("Project load failed: ") + exception.what();
                    } catch (...) {
                        error = "Unknown project load failure.";
                    }
                    const QString errorText = QString::fromUtf8(error.c_str());
                    QStringList tracks;
                    if (success) {
                        for (const auto& track : project.tracks) {
                            const QString label = QString::fromUtf8(track.name.c_str())
                                + QString("  ·  %1 clips  ·  %2 dB  ·  pan %3%4")
                                    .arg(static_cast<qulonglong>(track.clips.size()))
                                    .arg(track.gainDb, 0, 'f', 1)
                                    .arg(track.pan, 0, 'f', 2)
                                    .arg(track.muted ? "  ·  MUTED" : "");
                            tracks.push_back(label);
                        }
                    }
                    const QString name = success ? QString::fromUtf8(project.name.c_str()) : QString{};
                    QMetaObject::invokeMethod(this,
                        [this, success, errorText, tracks, name, createArrangementButton,
                         openArrangementButton, arrangementStatus, arrangementTracks] {
                            if (worker_.joinable()) worker_.join();
                            setBusy(false);
                            createArrangementButton->setEnabled(true);
                            openArrangementButton->setEnabled(true);
                            if (!success) {
                                arrangementStatus->setText("Не удалось открыть проект");
                                appendLog("ARRANGEMENT LOAD ERROR  " + errorText);
                                QMessageBox::warning(this, "Ошибка открытия проекта", errorText);
                                return;
                            }
                            arrangementTracks->clear();
                            arrangementTracks->addItems(tracks);
                            arrangementStatus->setText("Открыт проект: " + name);
                            appendLog("ARRANGEMENT OPENED  " + name);
                        }, Qt::QueuedConnection);
                });
            } catch (const std::exception& exception) {
                setBusy(false);
                createArrangementButton->setEnabled(true);
                openArrangementButton->setEnabled(true);
                arrangementStatus->setText("Не удалось запустить загрузку проекта");
                QMessageBox::critical(this, "Ошибка проекта", QString::fromUtf8(exception.what()));
            }
        });

    auto* outputTab = new QWidget();
    auto* outputLayout = new QVBoxLayout(outputTab);
    summaryLabel_ = new QLabel("Здесь появятся созданные WAV-файлы и параметры последней сессии.");
    summaryLabel_->setObjectName("mutedText");
    filesList_ = new QListWidget();
    filesList_->setAccessibleName("Созданные аудиофайлы");
    outputLayout->addWidget(summaryLabel_);
    outputLayout->addWidget(filesList_, 2);
    log_ = new QPlainTextEdit();
    log_->setAccessibleName("Журнал генерации и диагностики");
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(1000);
    log_->setPlaceholderText("Журнал генерации и диагностики…");
    outputLayout->addWidget(log_, 1);
    tabs->addTab(outputTab, "Результаты и журнал");
    connect(filesList_, &QListWidget::itemDoubleClicked, this, [](QListWidgetItem* item) {
        const QString path = item->data(Qt::UserRole).toString();
        if (!path.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });

    auto* about = new QWidget();
    auto* aboutLayout = new QVBoxLayout(about);
    auto* aboutText = new QLabel(
        "<h2>VentuSample — локальная звуковая рабочая станция</h2>"
        "<p>Процедурный генератор хип-хоп-сэмплов с воспроизводимыми seed-вариациями."
        " Все вычисления выполняются локально, WAV экспортируется в PCM16.</p>"
        "<h3>Профили</h3><p>Boom Bap · East Coast · Harlem Dip-Trap · G-Unit · Modern Trap · Atlanta Trap · UK Drill · UK Grime · Memphis · Jazz Rap · G-Funk · Boom Trap · Cripple Trill.</p>"
        "<h3>Что генерируется</h3><p>Полные лупы, мелодии, ударные, басовые партии и наборы одиночных сэмплов."
        " Каждая вариация получает независимый детерминированный seed.</p>"
        "<h3>Инженерные ограничения</h3><p>Офлайн-рендеринг; фиксированные диапазоны параметров; ограничение длительности и числа вариантов;"
        " отсутствие скрытой загрузки библиотек, сетевого телеметрирования и обращения к устройствам записи.</p>"
        "<p>0.1.0 · Windows / Linux / macOS (Qt 6 desktop target)</p>"
        "<p><b>Разработчик:</b> Ivan-VHS</p>");
    aboutText->setWordWrap(true);
    aboutLayout->addWidget(aboutText);
    aboutLayout->addStretch();
    tabs->addTab(about, "О приложении");

    root->addWidget(tabs, 1);
    setCentralWidget(central);

    connect(saveProfileButton, &QPushButton::clicked, this, &MainWindow::savePreset);
    connect(loadProfileButton, &QPushButton::clicked, this, &MainWindow::loadPreset);
    connect(pluginsButton, &QPushButton::clicked, this, [this] { showPlugins(); });
    connect(motionButton, &QPushButton::clicked, this, &MainWindow::showMotionSettings);
    connect(browseButton, &QPushButton::clicked, this, [this] {
        const QString initial = outputPath_->text().isEmpty()
            ? QStandardPaths::writableLocation(QStandardPaths::MusicLocation) : outputPath_->text();
        const QString directory = QFileDialog::getExistingDirectory(this, "Папка экспорта", initial);
        if (!directory.isEmpty()) outputPath_->setText(directory);
    });
    connect(sourceBrowse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, "Выбрать исходный WAV",
            QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
            "WAV PCM16 (*.wav *.WAV)");
        if (!path.isEmpty()) sourceSamplePath_->setText(path);
    });
    connect(sourceMixSlider_, &QSlider::valueChanged, this, [this](int value) {
        sourceMixValue_->setText(QString::number(value));
    });
    connect(rateBox_, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        const int rate = text.toInt();
        const int maximum = std::min(20000, static_cast<int>(rate * 0.49));
        lpSlider_->setMaximum(maximum);
        if (lpSlider_->value() > maximum) lpSlider_->setValue(maximum);
    });
    connect(generateButton_, &QPushButton::clicked, this, &MainWindow::startGeneration);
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
    bindShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), [this] {
        if (generateButton_ && generateButton_->isEnabled()) generateButton_->click();
    });
    for (int index = 0; index < 3; ++index) {
        bindShortcut(QKeySequence(QString("Ctrl+%1").arg(index + 1)), [this, index] {
            if (tabs_ && index < tabs_->count()) tabs_->setCurrentIndex(index);
        });
    }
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
    dialog.resize(920, 590);
    auto* root = new QVBoxLayout(&dialog);
    auto* intro = new QLabel("19 общих внутренних модулей · встроенный C++ host · версионированный Plugin API");
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto* columns = new QHBoxLayout();
    auto* list = new QListWidget(&dialog);
    auto* details = new QPlainTextEdit(&dialog);
    details->setReadOnly(true);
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

    const auto refresh = [this, list, details, selected] {
        const QString current = list->currentItem()
            ? list->currentItem()->data(Qt::UserRole).toString() : selected;
        list->clear();
        int selectedRow = 0;
        int row = 0;
        for (const auto& plugin : pluginManager_.plugins()) {
            const bool enabled = pluginManager_.isEnabled(plugin.id);
            auto* item = new QListWidgetItem(
                QString::fromStdString(plugin.name) + (enabled ? "   [ВКЛ]" : "   [ВЫКЛ]"), list);
            item->setData(Qt::UserRole, QString::fromStdString(plugin.id));
            if (QString::fromStdString(plugin.id) == current) selectedRow = row;
            ++row;
        }
        if (list->count() > 0) list->setCurrentRow(selectedRow);
        (void)details;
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
    applyMaterialPalette(&dialog,
        materialPaletteForTheme(themeBox_->currentData().toString()));
    updateDetails();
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
    tpdfDitherCheck_->setChecked(settings.value("tpdf_dither", false).toBool());
    midiExportCheck_->setChecked(settings.value("export_midi", false).toBool());
    normalizePeakCheck_->setChecked(settings.value("normalize_peak", false).toBool());
    targetPeakSpin_->setValue(settings.value("target_peak_dbfs", -1.0).toDouble());
    stochasticIntensitySlider_->setValue(settings.value("stochastic_intensity", 45).toInt());
    stochasticTriggerBox_->setCurrentIndex(std::clamp(settings.value("stochastic_trigger", 0).toInt(), 0, 2));
    const auto poolMask = static_cast<unsigned int>(settings.value("stochastic_pool_mask", 255).toUInt());
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect)
        stochasticPoolChecks_[effect]->setChecked((poolMask & (1u << effect)) != 0u);
    stochasticTopologyBox_->setCurrentIndex(std::clamp(settings.value("stochastic_topology", 0).toInt(), 0, 2));
    {
        const QSignalBlocker themeLoadGuard(themeBox_);
        const QString savedTheme = settings.value("theme").toString();
        const bool migrateLegacyDefault = settings.value("theme_profile_version", 1).toInt() < 2;
        if (!savedTheme.isEmpty()) {
            // Migrate the previous first-run default once; explicit future theme choices remain stable.
            const QString migratedTheme = migrateLegacyDefault
                    && savedTheme == QStringLiteral("imperial")
                ? QStringLiteral("lobster") : savedTheme;
            const int index = themeBox_->findData(migratedTheme);
            themeBox_->setCurrentIndex(index >= 0 ? index : 0);
            if (migratedTheme != savedTheme)
                settings.setValue("theme", migratedTheme);
        } else if (settings.contains("dark")) {
            themeBox_->setCurrentIndex(
                themeBox_->findData(settings.value("dark", false).toBool() ? "dark" : "light")
            );
        } else {
            themeBox_->setCurrentIndex(
                themeBox_->findData(QString::fromLatin1(mora::ui::defaultThemeId))
            );
        }
        settings.setValue("theme_profile_version", 2);
    }
    outputPath_->setText(settings.value("output", QStandardPaths::writableLocation(QStandardPaths::MusicLocation) + "/VentuSample").toString());
    sourceSamplePath_->setText(settings.value("source_sample", "").toString());
    sourceMixSlider_->setValue(settings.value("source_mix", 65).toInt());
    sourcePitchSpin_->setValue(settings.value("source_pitch", 0).toInt());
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
    const bool hasSavedFontSize = settings.contains("font_size");
    int savedFontSize = settings.value("font_size", 10).toInt();
    const int fontScaleVersion = settings.value("font_scale_version", hasSavedFontSize ? 3 : 4).toInt();
    if (hasSavedFontSize && fontScaleVersion < 3) {
        savedFontSize = (savedFontSize * 5 + 1) / 2;
    }
    if (hasSavedFontSize && fontScaleVersion < 4) {
        savedFontSize = (savedFontSize + 2) / 5;
        settings.setValue("font_scale_version", 4);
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
    settings.setValue("export_midi", midiExportCheck_->isChecked());
    settings.setValue("normalize_peak", normalizePeakCheck_->isChecked());
    settings.setValue("target_peak_dbfs", targetPeakSpin_->value());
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
    settings.setValue("source_mix", sourceMixSlider_->value());
    settings.setValue("source_pitch", sourcePitchSpin_->value());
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
    settings.setValue("font_scale_version", 4);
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
    const auto theme = selectedTheme == QStringLiteral("lobster")
        ? mora::ui::Theme::LobsterNoir
        : selectedTheme == QStringLiteral("imperial")
            ? mora::ui::Theme::Imperial
            : selectedTheme == QStringLiteral("dark")
                ? mora::ui::Theme::Dark
                : selectedTheme == QStringLiteral("light")
                ? mora::ui::Theme::Light
                : mora::ui::Theme::Amber;
    const auto palette = mora::ui::palette(theme);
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
        QMenu::item { padding: 8px 26px; border-radius: 5px; }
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
            font-size: 10pt;
        }
        QMainWindow { background: %1; }
        QGroupBox {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %4, stop:0.08 %3, stop:1 %1);
            border: 1px solid %4; border-top: 1px solid %5;
            border-bottom: 2px solid %1; border-left: 3px solid %6;
            border-radius: 10px; margin-top: 14px;
            padding: 16px 13px 13px; font-weight: 650;
        }
        QGroupBox::title {
            subcontrol-origin: margin; left: 12px; padding: 0 7px; color: %5;
            font-family: "Segoe UI", "Arial", "DejaVu Sans"; font-size: 10pt; font-weight: 700;
        }
        QWidget#materialChassis { background: transparent; }
        QGroupBox#materialPanel {
            background: transparent; border: 0; margin-top: 18px;
            padding: 24px 16px 15px; border-radius: 0;
        }
        QGroupBox#materialPanel::title {
            color: transparent; background: transparent; border: 0;
            padding: 0; margin: 0;
        }
        QPushButton#materialButton,
        QPushButton#primaryButton,
        QPushButton#dangerButton {
            background: transparent; border: 0; padding: 10px 16px;
            min-height: 32px; border-radius: 0;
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
            border-radius: 7px; padding: 8px 10px;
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
            border-radius: 4px; padding: 4px 8px;
            font-family: "Cascadia Mono", "Consolas", monospace;
            font-size: 10pt; font-weight: 800;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QListWidget:focus, QPlainTextEdit:focus, QPushButton:focus {
            border: 2px solid %9;
        }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:0.12 %3, stop:1 %1);
            color: %2; border: 1px solid %4; border-top: 1px solid %5;
            border-bottom: 2px solid %1; border-radius: 8px;
            padding: 10px 16px; min-height: 34px;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %7, stop:0.18 %8, stop:1 %3);
            border-color: %6; color: %2;
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %1, stop:1 %3);
            border-top: 2px solid %1; border-bottom: 1px solid %5;
            padding-top: 12px; padding-bottom: 8px;
        }
        QPushButton:disabled {
            color: %13; background: %1; border: 1px solid %4;
            border-top: 1px solid %4; border-bottom: 1px solid %4;
        }
        QPushButton#primaryButton { background: %6; color: %11; border: 1px solid %6; font-weight: 750; }
        QPushButton#primaryButton:hover { background: %7; border-color: %7; color: %12; }
        QPushButton#dangerButton { background: %7; color: %12; border: 1px solid %7; font-weight: 700; }
        QPushButton#dangerButton:hover { border-color: %6; }
        QSlider::groove:horizontal {
            height: 8px; background: %1; border: 1px solid %4;
            border-top: 1px solid %1; border-bottom: 1px solid %5; border-radius: 4px;
        }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %7, stop:1 %6);
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:0.42 %3, stop:1 %1);
            border: 1px solid %4; border-top: 1px solid %5;
            border-bottom: 2px solid %1; width: 22px; height: 22px;
            margin: -8px 0; border-radius: 6px;
        }
        QProgressBar {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %1, stop:0.5 %3, stop:1 %1);
            color: %2; border: 1px solid %4; border-top: 1px solid %1;
            border-bottom: 1px solid %5; border-radius: 6px;
            min-height: 10px; text-align: center;
        }
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %7, stop:0.45 %6, stop:1 %1);
            border-top: 1px solid %7; border-bottom: 1px solid %1;
            border-radius: 5px;
        }
        QLabel#paletteBadge { color: %11; background: %6; border: 1px solid %6; border-radius: 9px; padding: 5px 9px; font-size: 10px; font-weight: 800; }
        QLabel#brandTitle { color: %6; font-family: "Georgia", "Cambria", "Times New Roman"; font-size: 22px; font-weight: 800; }
        QLabel#brandSubtitle, QLabel#fieldLabel { color: %5; font-size: 10px; font-weight: 700; }
        QLabel#dialogHeading { color: %6; font-size: 20px; font-weight: 800; }
        QLabel#dialogSubtitle { color: %13; font-size: 10px; font-weight: 700; }
        QLabel#dialogNote { padding: 10px 12px; border: 1px solid %4; border-radius: 8px; }
        QLabel#dialogSectionTitle { color: %5; font-weight: 800; letter-spacing: 1px; }
        QLabel#heroTitle { color: %5; font-family: "Georgia", "Cambria", "Times New Roman"; font-size: 20px; font-weight: 750; }
        QLabel#heroSubtitle, QLabel#mutedText { color: %13; }
        QLabel#statusPill { color: %11; background: %6; border: 1px solid %6; border-radius: 10px; padding: 9px 13px; font-size: 10px; font-weight: 800; }
        QLabel#beatIndicator {
            color: %11;
            background: qradialgradient(cx:0.38, cy:0.26, radius:1.0, fx:0.38, fy:0.26,
                stop:0 %7, stop:0.48 %6, stop:1 %1);
            border: 1px solid %6; border-top: 1px solid %10;
            border-bottom: 2px solid %1; border-radius: 8px;
            padding: 5px 8px; font-size: 10px; font-weight: 800;
        }
        QTabWidget::pane {
            background: %1; border: 1px solid %4;
            border-top: 1px solid %5; border-bottom: 2px solid %1;
            border-radius: 9px; top: -1px;
        }
        QTabBar::tab {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:0.16 %3, stop:1 %1);
            color: %5; border: 1px solid %4; border-top: 1px solid %5;
            border-bottom: 2px solid %1;
            padding: 11px 17px; margin-right: 5px;
            border-top-left-radius: 7px; border-top-right-radius: 7px;
        }
        QTabBar::tab:hover { border-color: %6; }
        QTabBar::tab:selected {
            color: %2; background: %1; border-color: %6;
            border-bottom: 3px solid %6;
        }
        QCheckBox { spacing: 9px; padding: 3px; }
        QCheckBox::indicator {
            width: 22px; height: 22px; border: 1px solid %4;
            border-top: 1px solid %5; border-bottom: 2px solid %1;
            border-radius: 5px;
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
        QToolTip { background: %3; color: %2; border: 1px solid %4; padding: 6px 8px; }
        QScrollBar:vertical { background: %1; width: 12px; margin: 2px; }
        QScrollBar::handle:vertical { background: %4; min-height: 28px; border-radius: 6px; }
        QScrollBar::handle:vertical:hover { background: %6; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )QSS").arg(page, ink, surface, border, secondary, accent, signal, selection, focus, accentHover)
        .arg(onAccent).arg(onSignal).arg(muted);
    QString scalableStyle = style;
    scalableStyle.replace(QStringLiteral("font-size: 10pt"),
                          QString("font-size: %8pt").arg(interfaceFontSize_));
    setStyleSheet(scalableStyle);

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
    interfaceFontSize_ = 10;
    applyTheme();
    saveSettings();
    statusLabel_->setText("Размер интерфейса сброшен: 10 pt");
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
    p.sourceSamplePath = sourceSamplePath_->text().trimmed().toUtf8().toStdString();
    p.sourceMixPercent = sourceMixSlider_->value();
    p.sourcePitchSemitones = sourcePitchSpin_->value();
    p.busCompressionRatio = ratioSpin_->value();
    p.tripletRolls = tripletCheck_->isChecked();
    p.microHumanize = humanizeCheck_->isChecked();
    p.vinylDust = dustCheck_->isChecked();
    p.stochasticEnabled = stochasticCheck_->isChecked();
    p.tpdfDither = tpdfDitherCheck_->isChecked();
    p.exportMidi = midiExportCheck_->isChecked();
    p.normalizePeak = normalizePeakCheck_->isChecked();
    p.targetPeakDbfs = targetPeakSpin_->value();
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
    rateBox_->setCurrentText(QString::number(p.sampleRate));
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
    tpdfDitherCheck_->setChecked(p.tpdfDither);
    midiExportCheck_->setChecked(p.exportMidi);
    normalizePeakCheck_->setChecked(p.normalizePeak);
    targetPeakSpin_->setValue(p.targetPeakDbfs);
    stochasticIntensitySlider_->setValue(p.stochasticIntensityPercent);
    stochasticTriggerBox_->setCurrentIndex(p.stochasticTriggerMode);
    stochasticTopologyBox_->setCurrentIndex(p.stochasticTopology);
    for (std::size_t effect = 0; effect < stochasticPoolChecks_.size(); ++effect)
        stochasticPoolChecks_[effect]->setChecked((p.stochasticPluginMask & (1u << effect)) != 0u);
    sourceMixSlider_->setValue(p.sourceMixPercent);
    sourceMixValue_->setText(QString::number(p.sourceMixPercent));
    sourcePitchSpin_->setValue(p.sourcePitchSemitones);
    updateBeatSync();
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
    applyParameters(restored);
    saveSettings();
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
        applyParameters(*presetB_);
        presetShowsA_ = false;
        statusLabel_->setText("Активен набор B.");
    } else {
        applyParameters(*presetA_);
        presetShowsA_ = true;
        statusLabel_->setText("Активен набор A.");
    }
}

void MainWindow::setBusy(bool busy) {
    generateButton_->setEnabled(!busy);
    generateButton_->setText(busy ? "СОЗДАНИЕ НАБОРА СЭМПЛОВ…" : "СОЗДАТЬ SAMPLE PACK");
    progress_->setRange(0, busy ? 0 : 100);
    if (!busy) progress_->setValue(100);
    statusLabel_->setText(busy ? "Рендеринг выполняется в рабочем потоке. Интерфейс остаётся отзывчивым." : statusLabel_->text());
}

void MainWindow::appendLog(const QString& message) {
    log_->appendPlainText(message);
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
    setBusy(true);
    appendLog(QString("START  %1 BPM · %2 bars · %3 variants · seed %4")
        .arg(p.bpm).arg(p.bars).arg(p.variations).arg(p.seed));
    appendLog(QString("PROFILE  %1 / %2 / %3 / %4 Hz")
        .arg(q(ventu::toString(p.style)), q(ventu::toString(p.target)), q(ventu::toString(p.sampler)))
        .arg(p.sampleRate));
    appendLog(QString("KEY  %1 · scale: %2")
        .arg(keyBox_->currentText(), q(ventu::toString(p.scale))));

    try {
        worker_ = std::thread([this, p, canonical] {
            ventu::BatchResult result;
            try {
                result = ventu::generatePack(p, pathFromQString(canonical));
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
            QMetaObject::invokeMethod(this, [this, files, midiFiles, error, p, cadence] {
            if (worker_.joinable()) worker_.join();
            setBusy(false);
            if (!error.isEmpty()) {
                statusLabel_->setText("Ошибка экспорта — подробности в журнале.");
                appendLog("ERROR  " + error);
                QMessageBox::critical(this, "Ошибка генерации", error);
                return;
            }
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
            summaryLabel_->setText(QString("Создано файлов: %1 WAV + %2 MIDI + manifest · %3 BPM · %4 · %5 / %6 · seed %7 · %8 · предел пика −0,3 dBFS")
                .arg(files.size()).arg(midiFiles.size()).arg(p.bpm).arg(q(ventu::toString(p.style)))
                .arg(keyBox_->currentText(), q(ventu::toString(p.scale))).arg(p.seed).arg(cadenceLabel));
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

void MainWindow::closeEvent(QCloseEvent* event) {
    saveSettings();
    if (worker_.joinable()) worker_.join();
    event->accept();
}