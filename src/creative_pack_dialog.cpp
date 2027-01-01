#include "creative_pack_dialog.hpp"

#include "creative_pack.hpp"
#include "creative_prompt.hpp"

#include <QApplication>
#include <QByteArray>
#include <QClipboard>
#include <QGridLayout>
#include <QGroupBox>
#include <QPlainTextEdit>
#include <QSlider>
#include <QScrollArea>
#include <QFrame>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <exception>
#include <filesystem>

namespace {
std::filesystem::path pathFromQString(const QString& value) {
#ifdef _WIN32
    return std::filesystem::path(value.toStdWString());
#else
    const QByteArray bytes = value.toUtf8();
    return std::filesystem::u8path(
        std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
#endif
}

QString pathToQString(const std::filesystem::path& value) {
#ifdef _WIN32
    return QString::fromStdWString(value.wstring());
#else
    const auto text = value.u8string();
    return QString::fromUtf8(reinterpret_cast<const char*>(text.data()),
                             static_cast<qsizetype>(text.size()));
#endif
}

QStringList styleNames() {
    return {"Boom Bap", "East Coast", "Harlem Dip-Trap", "G-Unit", "Modern Trap",
            "Atlanta Trap", "UK Drill", "UK Grime", "Memphis", "Jazz Rap", "G-Funk",
            "Boom Trap", "Cripple Trill", "Billionaire Golden Era"};
}

QStringList scaleNames() {
    return {"Natural Minor", "Harmonic Minor", "Dorian", "Phrygian", "Major",
            "Minor Pentatonic"};
}

QStringList keyNames() {
    return {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
}
}

CreativePackDialog::CreativePackDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("VentuSample — Prompt / Pack / Beat Studio");
    setMinimumSize(900, 720);
    resize(1220, 940);
    setStyleSheet("QDialog{background:#090A0C;color:#F4F4F2;} QGroupBox{background:rgba(30,31,35,235);border:1px solid rgba(255,230,0,95);border-radius:12px;margin-top:14px;padding:12px;font-weight:700;} QGroupBox::title{subcontrol-origin:margin;left:14px;padding:0 6px;color:#FFE600;} QLineEdit,QPlainTextEdit,QComboBox,QSpinBox{background:#111216;color:#F4F4F2;border:1px solid #45474E;border-radius:7px;padding:7px;} QPushButton{background:#24252A;color:#F4F4F2;border:1px solid #686A70;border-radius:8px;padding:9px;font-weight:700;} QPushButton:hover{border-color:#FFE600;} QSlider::groove:horizontal{background:#3A3B41;height:5px;border-radius:2px;} QSlider::sub-page:horizontal{background:#FFE600;} QSlider::handle:horizontal{background:#FFE600;width:14px;margin:-5px 0;border-radius:7px;}");

    auto* dialogLayout = new QVBoxLayout(this);
    dialogLayout->setContentsMargins(8, 8, 8, 8);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* content = new QWidget(scroll);
    auto* root = new QVBoxLayout(content);
    auto* title = new QLabel("PROMPT → SAMPLE PACK → FULL BEAT");
    title->setStyleSheet("font-size:21px;font-weight:800;letter-spacing:1px;");
    auto* description = new QLabel(
        "Собери музыкальный промпт, Sample Pack и полноценный бит: full mix, stems, MIDI и one-shots. "
        "Локальный офлайн-рендер с воспроизводимым seed; CineForge SFX — опционально.");
    description->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(description);

    auto* promptBox=new QGroupBox("PROMPT LAB / CONCEPT → SOUND DNA → EDITABLE PROMPT",this);
    auto* promptLayout=new QGridLayout(promptBox);
    concept_=new QLineEdit("Nocturnal East Coast story with a cinematic edge",promptBox);concept_->setMaxLength(360);
    mood_=new QLineEdit("Nocturnal, confident, heavyweight",promptBox);
    sampleTexture_=new QLineEdit("Pitched soul and gospel vinyl chops",promptBox);
    drumFeel_=new QLineEdit("Swung East Coast boom-bap with modern trap hats",promptBox);
    bassCharacter_=new QLineEdit("Saturated mono sub with tight 808 accents",promptBox);
    arrangement_=new QLineEdit("DJ intro, verse pocket, wide hook, stripped bridge, decisive outro",promptBox);
    promptLayout->addWidget(new QLabel("CONCEPT"),0,0);promptLayout->addWidget(concept_,0,1,1,3);
    promptLayout->addWidget(new QLabel("MOOD"),1,0);promptLayout->addWidget(mood_,1,1);
    promptLayout->addWidget(new QLabel("SAMPLE TEXTURE"),1,2);promptLayout->addWidget(sampleTexture_,1,3);
    promptLayout->addWidget(new QLabel("DRUM FEEL"),2,0);promptLayout->addWidget(drumFeel_,2,1);
    promptLayout->addWidget(new QLabel("BASS CHARACTER"),2,2);promptLayout->addWidget(bassCharacter_,2,3);
    promptLayout->addWidget(new QLabel("ARRANGEMENT"),3,0);promptLayout->addWidget(arrangement_,3,1,1,3);
    const auto addSlider=[promptBox,promptLayout](const QString& name,int row,int initial,QSlider** out){
        promptLayout->addWidget(new QLabel(name,promptBox),row,0);*out=new QSlider(Qt::Horizontal,promptBox);
        (*out)->setRange(0,100);(*out)->setValue(initial);promptLayout->addWidget(*out,row,1,1,2);
        auto* value=new QLabel(QString::number(initial)+"%",promptBox);value->setMinimumWidth(42);promptLayout->addWidget(value,row,3);
        QObject::connect(*out,&QSlider::valueChanged,value,[value](int v){value->setText(QString::number(v)+"%");});
    };
    addSlider("ENERGY",4,78,&energy_);addSlider("SWING",5,58,&swing_);
    addSlider("GRIT / SATURATION",6,42,&grit_);addSlider("TRANSIENT PUNCH",7,84,&punch_);
    positivePrompt_=new QPlainTextEdit(promptBox);positivePrompt_->setMinimumHeight(68);
    negativePrompt_=new QPlainTextEdit(promptBox);negativePrompt_->setMaximumHeight(54);
    promptLayout->addWidget(new QLabel("POSITIVE PROMPT"),8,0);promptLayout->addWidget(positivePrompt_,8,1,1,3);
    promptLayout->addWidget(new QLabel("NEGATIVE PROMPT"),9,0);promptLayout->addWidget(negativePrompt_,9,1,1,3);
    auto* compose=new QPushButton("COMPOSE / REFRESH PROMPT",promptBox);
    auto* copy=new QPushButton("COPY POSITIVE PROMPT",promptBox);
    promptLayout->addWidget(compose,10,1);promptLayout->addWidget(copy,10,2);root->addWidget(promptBox);

    auto* form = new QFormLayout();
    packName_ = new QLineEdit("Ventu Creative Pack");
    packName_->setMaxLength(120);
    domain_ = new QComboBox();
    domain_->addItem("Игра / Game", static_cast<int>(ventu::CineForgeDomain::Game));
    domain_->addItem("Операционная система / OS", static_cast<int>(ventu::CineForgeDomain::OperatingSystem));
    domain_->addItem("Приложение / Application", static_cast<int>(ventu::CineForgeDomain::Application));
    mode_ = new QComboBox();
    mode_->addItem("По заданным параметрам", static_cast<int>(ventu::CreativePackMode::Parameters));
    mode_->addItem("Случайная генерация", static_cast<int>(ventu::CreativePackMode::Random));
    mode_->addItem("По аудиореференсу", static_cast<int>(ventu::CreativePackMode::Reference));

    style_ = new QComboBox();
    style_->addItems(styleNames());
    style_->setCurrentIndex(2);
    bpm_ = new QSpinBox();
    bpm_->setRange(60, 190);
    bpm_->setValue(93);
    key_ = new QComboBox();
    key_->addItems(keyNames());
    scale_ = new QComboBox();
    scale_->addItems(scaleNames());
    timbre_ = new QComboBox();
    timbre_->addItems({"Keys", "Bell", "Pluck", "Organ", "Brass", "Strings"});
    bars_ = new QSpinBox();
    bars_->setRange(1, 16);
    bars_->setValue(16);
    variations_ = new QSpinBox();
    variations_->setRange(1, 16);
    variations_->setValue(4);
    seed_ = new QSpinBox();
    seed_->setRange(0, 2147483647);
    seed_->setValue(0);
    sampleRate_ = new QComboBox();
    sampleRate_->addItems({"44100", "48000", "96000"});
    sampleRate_->setCurrentText("48000");

    form->addRow("НАЗВАНИЕ ПАКА", packName_);
    form->addRow("CINEFORGE SFX TARGET", domain_);
    form->addRow("СПОСОБ ГЕНЕРАЦИИ", mode_);
    form->addRow("ЖАНР / СТИЛЬ", style_);
    form->addRow("ТЕМП", bpm_);
    form->addRow("ТОНАЛЬНОСТЬ", key_);
    form->addRow("ЛАД", scale_);
    form->addRow("ТЕМБР", timbre_);
    form->addRow("ДЛИНА", bars_);
    form->addRow("МУЗЫКАЛЬНЫЕ ВАРИАЦИИ", variations_);
    form->addRow("SEED (0 = случайный)", seed_);
    form->addRow("ЧАСТОТА ДИСКРЕТИЗАЦИИ", sampleRate_);
    root->addWidget(new QLabel("SAMPLE PACK + FULL BEAT PARAMETERS"));
    root->addLayout(form);

    auto* referenceRow = new QHBoxLayout();
    referencePath_ = new QLineEdit();
    referencePath_->setPlaceholderText("Референс: PCM16 WAV, mono/stereo");
    auto* referenceBrowse = new QPushButton("Выбрать WAV…");
    referenceRow->addWidget(referencePath_, 1);
    referenceRow->addWidget(referenceBrowse);
    root->addLayout(referenceRow);

    auto* outputRow = new QHBoxLayout();
    outputPath_ = new QLineEdit();
    outputPath_->setPlaceholderText("Корневая папка, где будет создан новый пак");
    auto* outputBrowse = new QPushButton("Папка…");
    outputRow->addWidget(outputPath_, 1);
    outputRow->addWidget(outputBrowse);
    root->addLayout(outputRow);

    auto* assets = new QVBoxLayout();
    includeMusic_ = new QCheckBox("Музыкальные лупы и вариации");
    includeMusic_->setChecked(true);
    includeStems_ = new QCheckBox("Раздельные stems: Drums / Bass / Melody");
    includeStems_->setChecked(true);
    includeMidi_ = new QCheckBox("MIDI из тех же нотных событий");
    includeMidi_->setChecked(true);
    includeOneShots_ = new QCheckBox("Музыкальные one-shot: kick / snare / hat / clap / perc / bass / pluck");
    includeOneShots_->setChecked(true);
    includeCineForge_ = new QCheckBox("Полный доменный SFX-набор CineForge: 12 категорий × Dry/Wet/Attack/Body/Tail");
    includeCineForge_->setChecked(false);
    for (auto* check : {includeMusic_, includeStems_, includeMidi_, includeOneShots_, includeCineForge_})
        assets->addWidget(check);
    root->addWidget(new QLabel("СОСТАВ ПАКЕТА"));
    root->addLayout(assets);

    auto* note = new QLabel(
        "Референс используется для оценки темпа, тонального центра, спектрального баланса и плотности транзиентов. "
        "По нему создаётся новая композиция; исходная запись не переписывается. "
        "Музыкальный экспорт: PCM24, 4× oversampling, живое усиление, true-peak mastering и LUFS-контроль full mix. "
        "Текущий renderer — процедурный офлайн-генератор, а не нейросетевой text-to-audio. "
        "VSAS автоматически исправляет безопасные DC/True-Peak дефекты, повторно читает каждый WAV, "
        "сверяет SHA-256 и публикует пакет атомарно без очереди ручного одобрения. "
        "Внешние референсы и пользовательские семплы блокируют автоматическую дистрибуцию.");
    note->setWordWrap(true);
    note->setStyleSheet("padding:10px;border:1px solid palette(mid);border-radius:6px;");
    root->addWidget(note);

    status_ = new QLabel("Готово. Существующие папки пакетов не перезаписываются.");
    status_->setWordWrap(true);
    root->addWidget(status_);

    auto* actions = new QHBoxLayout();
    generateButton_ = new QPushButton("СОЗДАТЬ SAMPLE PACK + ПОЛНЫЙ БИТ");
    generateButton_->setMinimumHeight(44);
    generateButton_->setStyleSheet("font-weight:800;padding:9px;");
    closeButton_ = new QPushButton("Закрыть");
    actions->addStretch();
    actions->addWidget(generateButton_);
    actions->addWidget(closeButton_);
    root->addLayout(actions);

    connect(compose,&QPushButton::clicked,this,[this]{composePrompt();});
    connect(copy,&QPushButton::clicked,this,[this]{QApplication::clipboard()->setText(positivePrompt_->toPlainText());status_->setText("Prompt copied to clipboard.");});
    connect(referenceBrowse, &QPushButton::clicked, this, [this] { chooseReference(); });
    connect(outputBrowse, &QPushButton::clicked, this, [this] { chooseOutput(); });
    connect(mode_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int) { updateModeControls(); });
    connect(generateButton_, &QPushButton::clicked, this, [this] { generate(); });
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::accept);
    updateModeControls();
    composePrompt();
    scroll->setWidget(content);
    dialogLayout->addWidget(scroll);
}

CreativePackDialog::~CreativePackDialog() {
    if (worker_.joinable()) worker_.join();
}

ventu::CreativePromptRecipe CreativePackDialog::promptRecipe() const {
    ventu::CreativePromptRecipe r;
    const auto read=[](const QLineEdit* e){const QByteArray b=e->text().trimmed().toUtf8();return std::string(b.constData(),static_cast<std::size_t>(b.size()));};
    r.concept=read(concept_);r.mood=read(mood_);r.sampleTexture=read(sampleTexture_);
    r.drumFeel=read(drumFeel_);r.bassCharacter=read(bassCharacter_);r.arrangement=read(arrangement_);
    r.energyPercent=energy_->value();r.swingAmountPercent=swing_->value();r.gritPercent=grit_->value();r.punchPercent=punch_->value();return r;
}
void CreativePackDialog::composePrompt() {
    ventu::Parameters p;p.style=static_cast<ventu::Style>(style_->currentIndex());p.bpm=bpm_->value();
    p.rootNote=key_->currentIndex();p.scale=static_cast<ventu::Scale>(scale_->currentIndex());p.bars=bars_->value();
    ventu::CreativePromptDocument d;std::string error;
    if(!ventu::buildCreativePrompt(promptRecipe(),p,d,error)){status_->setText("Prompt error: "+QString::fromStdString(error));return;}
    positivePrompt_->setPlainText(QString::fromStdString(d.positive));negativePrompt_->setPlainText(QString::fromStdString(d.negative));
    status_->setText("Prompt composed · recipe controls are connected to the offline renderer.");
}
void CreativePackDialog::chooseReference() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Выбрать аудиореференс", referencePath_->text(),
        "PCM16 WAV (*.wav *.WAV)");
    if (!path.isEmpty()) referencePath_->setText(path);
}

void CreativePackDialog::chooseOutput() {
    const QString path = QFileDialog::getExistingDirectory(
        this, "Папка экспорта", outputPath_->text());
    if (!path.isEmpty()) outputPath_->setText(path);
}

void CreativePackDialog::updateModeControls() {
    const bool referenceMode = mode_->currentData().toInt() ==
        static_cast<int>(ventu::CreativePackMode::Reference);
    referencePath_->setEnabled(referenceMode);
    style_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    bpm_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    key_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    scale_->setEnabled(!referenceMode && mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
    timbre_->setEnabled(mode_->currentData().toInt() !=
        static_cast<int>(ventu::CreativePackMode::Random));
}

void CreativePackDialog::generate() {
    if (worker_.joinable()) worker_.join();
    if (outputPath_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Creative Pack Foundry", "Выбери папку для экспорта.");
        return;
    }
    const auto selectedMode = static_cast<ventu::CreativePackMode>(
        mode_->currentData().toInt());
    if (selectedMode == ventu::CreativePackMode::Reference &&
        referencePath_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Creative Pack Foundry", "Выбери PCM16 WAV-референс.");
        return;
    }

    ventu::CreativePackSettings settings;
    const QByteArray nameBytes = packName_->text().trimmed().toUtf8();
    settings.packName.assign(nameBytes.constData(), static_cast<std::size_t>(nameBytes.size()));
    settings.domain = static_cast<ventu::CineForgeDomain>(domain_->currentData().toInt());
    settings.mode = selectedMode;
    settings.promptRecipe=promptRecipe();
    const QByteArray positiveBytes=positivePrompt_->toPlainText().trimmed().toUtf8();
    const QByteArray negativeBytes=negativePrompt_->toPlainText().trimmed().toUtf8();
    settings.positivePrompt.assign(positiveBytes.constData(),static_cast<std::size_t>(positiveBytes.size()));
    settings.negativePrompt.assign(negativeBytes.constData(),static_cast<std::size_t>(negativeBytes.size()));
    settings.music.style = static_cast<ventu::Style>(style_->currentIndex());
    settings.music.target = ventu::Target::FullLoop;
    settings.music.bpm = bpm_->value();
    settings.music.rootNote = key_->currentIndex();
    settings.music.scale = static_cast<ventu::Scale>(scale_->currentIndex());
    settings.music.timbre = static_cast<ventu::Timbre>(timbre_->currentIndex());
    settings.music.bars = bars_->value();
    settings.musicVariations = variations_->value();
    settings.music.sampleRate = sampleRate_->currentText().toInt();
    settings.music.lowPassHz = std::min(18000, static_cast<int>(settings.music.sampleRate * 0.45));
    settings.music.masteringEnabled = true;
    settings.music.masteringNormalizeIntegratedLoudness = true;
    settings.music.masteringTargetIntegratedLufs = -14.0;
    settings.music.masteringMaxLoudnessGainDb = 9.0;
    settings.music.livingEnhancementEnabled = true;
    settings.music.livingWarmthPercent = 36;
    settings.music.livingTransientPunchPercent = 30;
    settings.music.livingStereoWidthPercent = 38;
    settings.music.livingDeHarshPercent = 28;
    settings.music.tpdfDither = true;
    settings.music.seed = seed_->value();
    settings.seed = static_cast<std::uint32_t>(seed_->value());
    settings.includeMusic = includeMusic_->isChecked();
    settings.includeStems = includeStems_->isChecked();
    settings.includeMidi = includeMidi_->isChecked();
    settings.includeOneShots = includeOneShots_->isChecked();
    settings.includeCineForge = includeCineForge_->isChecked();
    settings.referencePath = pathFromQString(referencePath_->text().trimmed());
    settings.outputDirectory = pathFromQString(outputPath_->text().trimmed());

    generateButton_->setEnabled(false);
    closeButton_->setEnabled(false);
    status_->setText("Офлайн-рендеринг выполняется в рабочем потоке…");

    worker_ = std::thread([this, settings] {
        ventu::CreativePackResult result;
        try {
            ventu::generateCreativePack(settings, result);
        } catch (const std::exception& exception) {
            result.error = std::string("Необработанная ошибка генерации: ") + exception.what();
        } catch (...) {
            result.error = "Неизвестная ошибка генерации пакета.";
        }
        QMetaObject::invokeMethod(this, [this, result = std::move(result)] {
            if (worker_.joinable()) worker_.join();
            generateButton_->setEnabled(true);
            closeButton_->setEnabled(true);
            if (!result.success) {
                status_->setText("Пакет не завершён: " + QString::fromStdString(result.error));
                QMessageBox::critical(this, "Prompt / Pack / Beat Studio",
                                      QString::fromStdString(result.error));
                return;
            }
            const QString releaseState = result.automaticReleaseEligible
                ? QStringLiteral("AUTO-DISTRIBUTION ELIGIBLE")
                : QStringLiteral("AUTOMATIC DISTRIBUTION BLOCKED");
            status_->setText(QString("ГОТОВО · %1 файлов · seed %2 · %3 · %4")
                .arg(static_cast<qulonglong>(result.files.size()))
                .arg(result.seed)
                .arg(releaseState)
                .arg(pathToQString(result.packDirectory)));
            QString details = QString("Пакет создан и автоматически проверен.\n\nПапка: %1\nManifest: %2\n\nАвтоматически исправлено WAV: %3\nПроверено после экспорта: %4/%5\nРешение публикации: %6")
                .arg(pathToQString(result.packDirectory),
                     pathToQString(result.manifestPath))
                .arg(static_cast<qulonglong>(result.audioQuality.automaticallyRepairedAssets))
                .arg(static_cast<qulonglong>(result.audioQuality.postExportVerifiedAssets))
                .arg(static_cast<qulonglong>(result.audioQuality.postExportAssets.size()))
                .arg(releaseState);
            for (const auto& reason : result.sourcePolicy.blockedReasons)
                details += QString("\nБлокирующая политика: %1").arg(QString::fromStdString(reason));
            if (result.referenceAnalyzed) {
                details += QString("\n\nРеференс: %1 BPM · tempo %2 · key %3 · swing %4%%")
                    .arg(result.reference.estimatedBpm)
                    .arg(result.reference.tempoConfidence, 0, 'f', 2)
                    .arg(QString::number(result.reference.rootNote))
                    .arg(result.reference.recommendedSwingPercent);
            }
            QMessageBox::information(this, "Prompt / Pack / Beat Studio", details);
        }, Qt::QueuedConnection);
    });
}
