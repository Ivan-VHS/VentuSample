#include "audio_player_dialog.hpp"

#include "native_dsp/ventu_audio.h"

#include <QAbstractItemView>
#include <QAudioDevice>
#include <QAudioOutput>
#include <QComboBox>
#include <QMediaDevices>
#include <QMediaMetaData>
#include <QPainter>
#include <QPointer>
#include <QRunnable>
#include <QThreadPool>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <QStringConverter>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMimeData>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QShortcut>
#include <QVBoxLayout>
#include <QMetaObject>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace ventu {
namespace {

constexpr int kMaximumQueueSize = 512;
constexpr int kMaximumDirectoryEntries = 10000;
constexpr int kMaximumWaveformColumns = 1800;
constexpr qint64 kMaximumPlaylistBytes = 1024 * 1024;

const QStringList& audioNameFilters() {
    static const QStringList filters{
        QStringLiteral("*.wav"), QStringLiteral("*.wave"),
        QStringLiteral("*.aif"), QStringLiteral("*.aiff"),
        QStringLiteral("*.flac"), QStringLiteral("*.mp3"),
        QStringLiteral("*.ogg"), QStringLiteral("*.opus"),
        QStringLiteral("*.m4a"), QStringLiteral("*.aac"),
        QStringLiteral("*.wma")
    };
    return filters;
}

QString audioDialogFilter() {
    return QStringLiteral(
        "Audio files (*.wav *.wave *.aif *.aiff *.flac *.mp3 *.ogg *.opus *.m4a *.aac *.wma);;"
        "All files (*.*)");
}

QPushButton* makeButton(const QString& text, const QString& name, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName(name);
    button->setMinimumHeight(38);
    button->setFocusPolicy(Qt::StrongFocus);
    return button;
}

QFrame* makeCard(QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("playerCard"));
    card->setFrameShape(QFrame::NoFrame);
    return card;
}

} // namespace

AudioWaveformView::AudioWaveformView(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAccessibleName(QStringLiteral("Waveform preview"));
    setAccessibleDescription(
        QStringLiteral("PCM16 WAV min/max envelope. Source audio is not changed."));
}

void AudioWaveformView::setEnvelope(std::vector<float> minimum,
                                    std::vector<float> maximum) {
    if (minimum.size() != maximum.size()) {
        clearEnvelope();
        return;
    }
    minimum_ = std::move(minimum);
    maximum_ = std::move(maximum);
    update();
}

void AudioWaveformView::clearEnvelope() {
    minimum_.clear();
    maximum_.clear();
    update();
}

void AudioWaveformView::setPlayhead(double fraction) {
    if (!std::isfinite(fraction)) fraction = 0.0;
    playhead_ = std::clamp(fraction, 0.0, 1.0);
    update();
}

void AudioWaveformView::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor("#171113"));
    const QRectF area = QRectF(rect()).adjusted(12.0, 10.0, -12.0, -10.0);

    painter.setPen(QPen(QColor("#514044"), 1.0, Qt::DotLine));
    for (int line = 1; line < 4; ++line) {
        const qreal y = area.top() + area.height() * line / 4.0;
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }
    painter.setPen(QPen(QColor("#765D61"), 1.0));
    painter.drawLine(QPointF(area.left(), area.center().y()),
                     QPointF(area.right(), area.center().y()));

    if (minimum_.empty() || minimum_.size() != maximum_.size()) {
        painter.setPen(QColor("#AA9DA0"));
        painter.drawText(area, Qt::AlignCenter,
                         QStringLiteral("WAVEFORM PREVIEW  /  PCM16 WAV"));
    } else {
        painter.setPen(QPen(QColor("#E36B6C"), 1.0, Qt::SolidLine, Qt::RoundCap));
        const qreal center = area.center().y();
        const qreal amplitude = area.height() * 0.46;
        const qreal step = area.width() /
            static_cast<qreal>(std::max<std::size_t>(1u, minimum_.size()));
        for (std::size_t index = 0u; index < minimum_.size(); ++index) {
            const qreal x = area.left() + (static_cast<qreal>(index) + 0.5) * step;
            const qreal upper = center - static_cast<qreal>(maximum_[index]) * amplitude;
            const qreal lower = center - static_cast<qreal>(minimum_[index]) * amplitude;
            painter.drawLine(QPointF(x, upper), QPointF(x, lower));
        }
    }

    const qreal playheadX = area.left() + area.width() * playhead_;
    painter.setPen(QPen(QColor("#FFF4F3"), 1.5));
    painter.drawLine(QPointF(playheadX, area.top()),
                     QPointF(playheadX, area.bottom()));
}

AudioPlayerDialog::AudioPlayerDialog(QWidget* parent)
    : QDialog(parent),
      player_(new QMediaPlayer(this)),
      output_(new QAudioOutput(this)),
      mediaDevices_(new QMediaDevices(this)),
      waveformPool_(new QThreadPool(this)) {
    player_->setAudioOutput(output_);
    output_->setVolume(0.75f);
    waveformPool_->setMaxThreadCount(1);
    waveformPool_->setExpiryTimeout(0);
    setAcceptDrops(true);
    buildUi();
    refreshAudioDevices();

    connect(mediaDevices_, &QMediaDevices::audioOutputsChanged,
            this, &AudioPlayerDialog::refreshAudioDevices);
    connect(player_, &QMediaPlayer::positionChanged,
            this, &AudioPlayerDialog::updatePosition);
    connect(player_, &QMediaPlayer::durationChanged,
            this, &AudioPlayerDialog::updateDuration);
    connect(player_, &QMediaPlayer::playbackStateChanged,
            this, &AudioPlayerDialog::updatePlaybackState);
    connect(player_, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::EndOfMedia) {
                    handleTrackEnd();
                } else if (status == QMediaPlayer::LoadedMedia) {
                    setStatus(QStringLiteral("Готово к воспроизведению"));
                } else if (status == QMediaPlayer::BufferingMedia) {
                    setStatus(QStringLiteral("Буферизация…"));
                } else if (status == QMediaPlayer::StalledMedia) {
                    setStatus(QStringLiteral("Ожидание аудиоданных…"));
                }
            });
    connect(player_, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error error, const QString& message) {
                if (error != QMediaPlayer::NoError) {
                    setStatus(message.isEmpty()
                        ? QStringLiteral("Ошибка декодирования или аудиоустройства")
                        : message);
                }
            });

    connect(playButton_, &QPushButton::clicked,
            this, &AudioPlayerDialog::togglePlayback);
    connect(playlist_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem* item) {
                if (item) playAt(playlist_->row(item), true);
            });
    connect(seekSlider_, &QSlider::sliderPressed,
            this, [this] { seeking_ = true; });
    connect(seekSlider_, &QSlider::sliderReleased, this, [this] {
        if (durationMs_ > 0) player_->setPosition(seekSlider_->value());
        seeking_ = false;
    });
    connect(volumeSlider_, &QSlider::valueChanged, this, [this](int value) {
        output_->setVolume(static_cast<float>(value) / 100.0f);
        volumeValue_->setText(QStringLiteral("%1%").arg(value));
        if (output_->isMuted() && value > 0) {
            output_->setMuted(false);
            muteButton_->setText(QStringLiteral("SOUND ON"));
        }
    });
    connect(rateSlider_, &QSlider::valueChanged, this, [this](int value) {
        const qreal rate = static_cast<qreal>(value) / 100.0;
        player_->setPlaybackRate(rate);
        rateValue_->setText(QStringLiteral("%1×").arg(rate, 0, 'f', 2));
    });
    connect(outputDeviceBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index < 0) return;
                const QAudioDevice device =
                    outputDeviceBox_->itemData(index).value<QAudioDevice>();
                output_->setDevice(device);
                setStatus(QStringLiteral("Аудиовыход: ") + outputDeviceBox_->currentText());
            });

    auto* openShortcut = new QShortcut(QKeySequence::Open, this);
    connect(openShortcut, &QShortcut::activated,
            this, &AudioPlayerDialog::openAudioFiles);
    auto* playShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(playShortcut, &QShortcut::activated,
            this, &AudioPlayerDialog::togglePlayback);
    auto* previousShortcut = new QShortcut(QKeySequence(Qt::Key_Left), this);
    connect(previousShortcut, &QShortcut::activated, this, [this] {
        if (player_->duration() > 0) {
            player_->setPosition(std::max<qint64>(0, player_->position() - 5000));
        }
    });
    auto* nextShortcut = new QShortcut(QKeySequence(Qt::Key_Right), this);
    connect(nextShortcut, &QShortcut::activated, this, [this] {
        if (player_->duration() > 0) {
            player_->setPosition(std::min(player_->duration(), player_->position() + 5000));
        }
    });
}

AudioPlayerDialog::~AudioPlayerDialog() {
    ++waveformRequest_;
    if (waveformPool_) {
        waveformPool_->clear();
        waveformPool_->waitForDone();
    }
    player_->stop();
}

void AudioPlayerDialog::buildUi() {
    setWindowTitle(QStringLiteral("VentuSample — Audio Player"));
    setMinimumSize(820, 560);
    resize(1080, 700);

    setStyleSheet(QStringLiteral(R"(
        QDialog {
            background: #100d0e;
            color: #f4eeee;
            font-family: "Segoe UI", "Inter", sans-serif;
            font-size: 10pt;
        }
        QLabel { color: #f4eeee; }
        QLabel#eyebrow {
            color: #ed7773;
            font-size: 8pt;
            font-weight: 700;
            letter-spacing: 2px;
        }
        QLabel#trackTitle {
            color: #fff9f7;
            font-size: 19pt;
            font-weight: 700;
        }
        QLabel#mutedText { color: #aa9da0; }
        QLabel#statusText { color: #d7b8b7; font-size: 9pt; }
        QFrame#playerCard {
            background: #191416;
            border: 1px solid #39292b;
            border-radius: 14px;
        }
        QPushButton {
            background: #241c1e;
            color: #f1e8e8;
            border: 1px solid #493638;
            border-radius: 9px;
            padding: 8px 12px;
        }
        QPushButton:hover {
            background: #312326;
            border-color: #a34f50;
        }
        QPushButton:pressed { background: #4a292b; }
        QPushButton:disabled { color: #75696b; background: #191517; border-color: #2b2224; }
        QPushButton#playButton {
            background: #d95759;
            color: #fffafa;
            border: 1px solid #f07875;
            border-radius: 13px;
            min-width: 78px;
            min-height: 48px;
            font-size: 12pt;
            font-weight: 800;
        }
        QPushButton#playButton:hover { background: #eb6969; }
        QPushButton[active="true"] {
            background: #542a2d;
            border-color: #e36b6c;
            color: #fff4f3;
        }
        QListWidget {
            background: #120f10;
            color: #e9dfdf;
            border: 1px solid #36292b;
            border-radius: 10px;
            outline: none;
            padding: 6px;
        }
        QListWidget::item {
            min-height: 38px;
            padding: 8px 10px;
            border-bottom: 1px solid #282022;
            border-radius: 6px;
        }
        QListWidget::item:selected {
            background: #382326;
            color: #fff8f7;
            border: 1px solid #985254;
        }
        QSlider::groove:horizontal {
            height: 5px;
            background: #423436;
            border-radius: 2px;
        }
        QSlider::sub-page:horizontal {
            background: #df6665;
            border-radius: 2px;
        }
        QSlider::handle:horizontal {
            width: 15px;
            margin: -6px 0;
            border-radius: 7px;
            background: #fff0ed;
            border: 2px solid #df6665;
        }
    )"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(14);

    auto* header = new QHBoxLayout();
    auto* brand = new QVBoxLayout();
    auto* eyebrow = new QLabel(QStringLiteral("VENTUSAMPLE  /  LOCAL AUDIO DECK"));
    eyebrow->setObjectName(QStringLiteral("eyebrow"));
    auto* heading = new QLabel(QStringLiteral("Audio Player"));
    heading->setFont(QFont(QStringLiteral("Segoe UI"), 21, QFont::DemiBold));
    auto* note = new QLabel(QStringLiteral("Локальное воспроизведение · очередь · точный транспорт"));
    note->setObjectName(QStringLiteral("mutedText"));
    brand->addWidget(eyebrow);
    brand->addWidget(heading);
    brand->addWidget(note);
    header->addLayout(brand);
    header->addStretch();
    auto* engine = new QLabel(QStringLiteral("QT MULTIMEDIA  •  LOCAL FILES"));
    engine->setObjectName(QStringLiteral("eyebrow"));
    header->addWidget(engine, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* transport = makeCard(this);
    auto* transportLayout = new QVBoxLayout(transport);
    transportLayout->setContentsMargins(20, 18, 20, 16);
    transportLayout->setSpacing(12);

    auto* trackRow = new QHBoxLayout();
    auto* trackInfo = new QVBoxLayout();
    trackTitle_ = new QLabel(QStringLiteral("Ничего не выбрано"));
    trackTitle_->setObjectName(QStringLiteral("trackTitle"));
    trackSubtitle_ = new QLabel(QStringLiteral("Добавь WAV, AIFF, FLAC, MP3, OGG или другой локальный файл"));
    trackSubtitle_->setObjectName(QStringLiteral("mutedText"));
    trackSubtitle_->setWordWrap(true);
    trackInfo->addWidget(trackTitle_);
    trackInfo->addWidget(trackSubtitle_);
    trackRow->addLayout(trackInfo, 1);
    statusLabel_ = new QLabel(QStringLiteral("ОЧЕРЕДЬ ОЖИДАЕТ ФАЙЛЫ"));
    statusLabel_->setObjectName(QStringLiteral("statusText"));
    statusLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusLabel_->setWordWrap(true);
    trackRow->addWidget(statusLabel_, 0);
    transportLayout->addLayout(trackRow);

    waveform_ = new AudioWaveformView(transport);
    waveform_->setObjectName(QStringLiteral("audioWaveform"));
    transportLayout->addWidget(waveform_);

    auto* seekRow = new QHBoxLayout();
    timeLabel_ = new QLabel(QStringLiteral("00:00"));
    durationLabel_ = new QLabel(QStringLiteral("00:00"));
    timeLabel_->setObjectName(QStringLiteral("mutedText"));
    durationLabel_->setObjectName(QStringLiteral("mutedText"));
    seekSlider_ = new QSlider(Qt::Horizontal, transport);
    seekSlider_->setRange(0, 0);
    seekSlider_->setEnabled(false);
    seekSlider_->setAccessibleName(QStringLiteral("Позиция воспроизведения"));
    seekSlider_->setToolTip(QStringLiteral("Перемотка по дорожке"));
    seekRow->addWidget(timeLabel_);
    seekRow->addWidget(seekSlider_, 1);
    seekRow->addWidget(durationLabel_);
    transportLayout->addLayout(seekRow);

    auto* controls = new QHBoxLayout();
    controls->setSpacing(8);
    auto* previousButton = makeButton(QStringLiteral("|◀"), QStringLiteral("transportButton"), transport);
    auto* stopButton = makeButton(QStringLiteral("■"), QStringLiteral("transportButton"), transport);
    playButton_ = makeButton(QStringLiteral("▶"), QStringLiteral("playButton"), transport);
    auto* nextButton = makeButton(QStringLiteral("▶|"), QStringLiteral("transportButton"), transport);
    repeatButton_ = makeButton(QStringLiteral("REPEAT · OFF"), QStringLiteral("modeButton"), transport);
    shuffleButton_ = makeButton(QStringLiteral("SHUFFLE · OFF"), QStringLiteral("modeButton"), transport);
    muteButton_ = makeButton(QStringLiteral("SOUND ON"), QStringLiteral("modeButton"), transport);
    controls->addStretch();
    controls->addWidget(previousButton);
    controls->addWidget(stopButton);
    controls->addWidget(playButton_);
    controls->addWidget(nextButton);
    controls->addWidget(repeatButton_);
    controls->addWidget(shuffleButton_);
    controls->addWidget(muteButton_);
    controls->addStretch();
    transportLayout->addLayout(controls);
    root->addWidget(transport);

    auto* lower = new QHBoxLayout();
    lower->setSpacing(14);

    auto* queueCard = makeCard(this);
    auto* queueLayout = new QVBoxLayout(queueCard);
    queueLayout->setContentsMargins(16, 14, 16, 14);
    auto* queueHeader = new QHBoxLayout();
    auto* queueTitle = new QLabel(QStringLiteral("PLAY QUEUE"));
    queueTitle->setObjectName(QStringLiteral("eyebrow"));
    queueCount_ = new QLabel(QStringLiteral("0 tracks"));
    queueCount_->setObjectName(QStringLiteral("mutedText"));
    queueHeader->addWidget(queueTitle);
    queueHeader->addStretch();
    queueHeader->addWidget(queueCount_);
    queueLayout->addLayout(queueHeader);

    playlist_ = new QListWidget(queueCard);
    playlist_->setSelectionMode(QAbstractItemView::SingleSelection);
    playlist_->setUniformItemSizes(true);
    playlist_->setAccessibleName(QStringLiteral("Очередь воспроизведения"));
    playlist_->setToolTip(QStringLiteral("Двойной щелчок запускает дорожку"));
    queueLayout->addWidget(playlist_, 1);

    auto* queueActions = new QHBoxLayout();
    auto* addButton = makeButton(QStringLiteral("＋ Добавить файлы"), QStringLiteral("queueAction"), queueCard);
    auto* folderButton = makeButton(QStringLiteral("＋ Папка"), QStringLiteral("queueAction"), queueCard);
    auto* openPlaylistButton = makeButton(QStringLiteral("M3U ↓"), QStringLiteral("queueAction"), queueCard);
    auto* savePlaylistButton = makeButton(QStringLiteral("M3U ↑"), QStringLiteral("queueAction"), queueCard);
    auto* removeButton = makeButton(QStringLiteral("Удалить"), QStringLiteral("queueAction"), queueCard);
    auto* clearButton = makeButton(QStringLiteral("Очистить"), QStringLiteral("queueAction"), queueCard);
    queueActions->addWidget(addButton);
    queueActions->addWidget(folderButton);
    queueActions->addWidget(openPlaylistButton);
    queueActions->addWidget(savePlaylistButton);
    queueActions->addStretch();
    queueActions->addWidget(removeButton);
    queueActions->addWidget(clearButton);
    queueLayout->addLayout(queueActions);
    lower->addWidget(queueCard, 7);

    auto* settingsCard = makeCard(this);
    auto* settingsLayout = new QVBoxLayout(settingsCard);
    settingsLayout->setContentsMargins(16, 14, 16, 14);
    settingsLayout->setSpacing(12);

    auto* playbackTitle = new QLabel(QStringLiteral("PLAYBACK"));
    playbackTitle->setObjectName(QStringLiteral("eyebrow"));
    settingsLayout->addWidget(playbackTitle);

    auto* volumeHeader = new QHBoxLayout();
    auto* volumeTitle = new QLabel(QStringLiteral("Громкость"));
    volumeTitle->setObjectName(QStringLiteral("mutedText"));
    volumeValue_ = new QLabel(QStringLiteral("75%"));
    volumeHeader->addWidget(volumeTitle);
    volumeHeader->addStretch();
    volumeHeader->addWidget(volumeValue_);
    settingsLayout->addLayout(volumeHeader);
    volumeSlider_ = new QSlider(Qt::Horizontal, settingsCard);
    volumeSlider_->setRange(0, 100);
    volumeSlider_->setValue(75);
    volumeSlider_->setAccessibleName(QStringLiteral("Громкость"));
    settingsLayout->addWidget(volumeSlider_);

    auto* rateHeader = new QHBoxLayout();
    auto* rateTitle = new QLabel(QStringLiteral("Скорость"));
    rateTitle->setObjectName(QStringLiteral("mutedText"));
    rateValue_ = new QLabel(QStringLiteral("1.00×"));
    rateHeader->addWidget(rateTitle);
    rateHeader->addStretch();
    rateHeader->addWidget(rateValue_);
    settingsLayout->addLayout(rateHeader);
    rateSlider_ = new QSlider(Qt::Horizontal, settingsCard);
    rateSlider_->setRange(75, 125);
    rateSlider_->setSingleStep(5);
    rateSlider_->setValue(100);
    rateSlider_->setAccessibleName(QStringLiteral("Скорость воспроизведения"));
    settingsLayout->addWidget(rateSlider_);

    auto* outputTitle = new QLabel(QStringLiteral("Аудиовыход"));
    outputTitle->setObjectName(QStringLiteral("mutedText"));
    settingsLayout->addWidget(outputTitle);
    outputDeviceBox_ = new QComboBox(settingsCard);
    outputDeviceBox_->setAccessibleName(QStringLiteral("Системный аудиовыход"));
    outputDeviceBox_->setMinimumHeight(36);
    settingsLayout->addWidget(outputDeviceBox_);

    settingsLayout->addSpacing(8);
    auto* tip = new QLabel(QStringLiteral(
        "Пробел — пауза / воспроизведение\n"
        "← / → — перемотка на 5 секунд\n"
        "Ctrl + O — добавить аудиофайлы\n\n"
        "Совместимость декодирования зависит от Qt Multimedia и системных кодеков."));
    tip->setObjectName(QStringLiteral("mutedText"));
    tip->setWordWrap(true);
    settingsLayout->addWidget(tip);
    settingsLayout->addStretch();
    lower->addWidget(settingsCard, 3);
    root->addLayout(lower, 1);

    auto* footer = new QHBoxLayout();
    auto* footerLeft = new QLabel(QStringLiteral("VENTUSAMPLE  /  PLAYER MODULE"));
    footerLeft->setObjectName(QStringLiteral("eyebrow"));
    auto* footerRight = new QLabel(QStringLiteral("Перетащи аудиофайлы сюда"));
    footerRight->setObjectName(QStringLiteral("mutedText"));
    footer->addWidget(footerLeft);
    footer->addStretch();
    footer->addWidget(footerRight);
    root->addLayout(footer);

    connect(previousButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::playPrevious);
    connect(stopButton, &QPushButton::clicked, player_, &QMediaPlayer::stop);
    connect(nextButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::playNext);
    connect(repeatButton_, &QPushButton::clicked, this, [this] {
        repeatMode_ = (repeatMode_ + 1) % 3;
        const QStringList names{
            QStringLiteral("REPEAT · OFF"),
            QStringLiteral("REPEAT · ALL"),
            QStringLiteral("REPEAT · ONE")
        };
        repeatButton_->setText(names.at(repeatMode_));
        repeatButton_->setProperty("active", repeatMode_ != 0);
        repeatButton_->style()->unpolish(repeatButton_);
        repeatButton_->style()->polish(repeatButton_);
    });
    connect(shuffleButton_, &QPushButton::clicked, this, [this] {
        shuffleEnabled_ = !shuffleEnabled_;
        shuffleButton_->setText(shuffleEnabled_
            ? QStringLiteral("SHUFFLE · ON")
            : QStringLiteral("SHUFFLE · OFF"));
        shuffleButton_->setProperty("active", shuffleEnabled_);
        shuffleButton_->style()->unpolish(shuffleButton_);
        shuffleButton_->style()->polish(shuffleButton_);
    });
    connect(muteButton_, &QPushButton::clicked, this, [this] {
        const bool muted = !output_->isMuted();
        output_->setMuted(muted);
        muteButton_->setText(muted
            ? QStringLiteral("SOUND OFF")
            : QStringLiteral("SOUND ON"));
        muteButton_->setProperty("active", muted);
        muteButton_->style()->unpolish(muteButton_);
        muteButton_->style()->polish(muteButton_);
    });
    connect(addButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::openAudioFiles);
    connect(folderButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::addAudioFolder);
    connect(openPlaylistButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::openPlaylist);
    connect(savePlaylistButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::savePlaylist);
    connect(removeButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::removeSelectedTrack);
    connect(clearButton, &QPushButton::clicked,
            this, &AudioPlayerDialog::clearQueue);
}

void AudioPlayerDialog::openAudioFiles() {
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("Добавить аудиофайлы"), QString(),
        audioDialogFilter());
    addFiles(files);
}

void AudioPlayerDialog::addAudioFolder() {
    const QString directory = QFileDialog::getExistingDirectory(
        this, QStringLiteral("Добавить папку с аудио"));
    if (directory.isEmpty()) return;

    QStringList files;
    QDirIterator iterator(directory, audioNameFilters(),
                          QDir::Files, QDirIterator::Subdirectories);
    while (iterator.hasNext()) files.append(iterator.next());
    addFiles(files);
}

void AudioPlayerDialog::addFiles(const QStringList& paths) {
    int added = 0;
    for (const QString& path : paths) {
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile()) continue;
        const QUrl url = QUrl::fromLocalFile(info.absoluteFilePath());
        const bool duplicate = std::any_of(
            tracks_.cbegin(), tracks_.cend(),
            [&url](const QUrl& existing) { return existing == url; });
        if (duplicate) continue;

        tracks_.append(url);
        auto* item = new QListWidgetItem(info.fileName(), playlist_);
        item->setData(Qt::UserRole, url);
        item->setToolTip(info.absoluteFilePath());
        ++added;
    }

    updateQueueCount();
    if (currentIndex_ < 0 && !tracks_.isEmpty()) {
        playlist_->setCurrentRow(0);
        updateTrackDisplay();
        setStatus(QStringLiteral("Очередь готова · выбери дорожку для старта"));
    } else if (added > 0) {
        setStatus(QStringLiteral("Добавлено дорожек: %1").arg(added));
    } else if (!paths.isEmpty()) {
        setStatus(QStringLiteral("Подходящие новые файлы не найдены"));
    }
}

void AudioPlayerDialog::playAt(int index, bool startPlayback) {
    if (index < 0 || index >= tracks_.size()) return;

    currentIndex_ = index;
    playlist_->setCurrentRow(index);
    const QFileInfo info(tracks_.at(index).toLocalFile());
    trackTitle_->setText(info.completeBaseName().isEmpty()
        ? info.fileName() : info.completeBaseName());
    trackSubtitle_->setText(info.absoluteFilePath());
    durationMs_ = 0;
    seekSlider_->setRange(0, 0);
    seekSlider_->setEnabled(false);
    timeLabel_->setText(QStringLiteral("00:00"));
    durationLabel_->setText(QStringLiteral("00:00"));
    player_->setSource(tracks_.at(index));
    setStatus(QStringLiteral("Загрузка дорожки…"));
    if (startPlayback) player_->play();
}

void AudioPlayerDialog::togglePlayback() {
    if (player_->playbackState() == QMediaPlayer::PlayingState) {
        player_->pause();
        return;
    }
    if (currentIndex_ < 0) {
        if (tracks_.isEmpty()) {
            openAudioFiles();
            if (tracks_.isEmpty()) return;
        }
        playAt(playlist_->currentRow() >= 0 ? playlist_->currentRow() : 0, true);
        return;
    }
    player_->play();
}

void AudioPlayerDialog::playPrevious() {
    if (player_->position() > 3000) {
        player_->setPosition(0);
        return;
    }
    if (tracks_.isEmpty()) return;
    int index = currentIndex_ - 1;
    if (index < 0) index = tracks_.size() - 1;
    playAt(index, true);
}

void AudioPlayerDialog::playNext() {
    if (tracks_.isEmpty()) return;
    int index = currentIndex_ + 1;
    if (shuffleEnabled_ && tracks_.size() > 1) {
        do {
            index = QRandomGenerator::global()->bounded(tracks_.size());
        } while (index == currentIndex_);
    } else if (index >= tracks_.size()) {
        index = 0;
    }
    playAt(index, true);
}

void AudioPlayerDialog::handleTrackEnd() {
    if (repeatMode_ == 2 && currentIndex_ >= 0) {
        player_->setPosition(0);
        player_->play();
        return;
    }
    if (currentIndex_ + 1 < tracks_.size()) {
        playNext();
        return;
    }
    if (repeatMode_ == 1 && !tracks_.isEmpty()) {
        playAt(0, true);
        return;
    }
    player_->stop();
    setStatus(QStringLiteral("Очередь завершена"));
}

void AudioPlayerDialog::removeSelectedTrack() {
    const int row = playlist_->currentRow();
    if (row < 0 || row >= tracks_.size()) return;

    const bool removedCurrent = row == currentIndex_;
    if (removedCurrent) {
        player_->stop();
        player_->setSource(QUrl());
        currentIndex_ = -1;
    }
    tracks_.removeAt(row);
    delete playlist_->takeItem(row);

    if (row < currentIndex_) --currentIndex_;
    if (removedCurrent && !tracks_.isEmpty()) {
        currentIndex_ = std::min(row, tracks_.size() - 1);
        playlist_->setCurrentRow(currentIndex_);
    }
    updateQueueCount();
    updateTrackDisplay();
    setStatus(QStringLiteral("Дорожка удалена из очереди"));
}

void AudioPlayerDialog::clearQueue() {
    player_->stop();
    player_->setSource(QUrl());
    tracks_.clear();
    playlist_->clear();
    currentIndex_ = -1;
    durationMs_ = 0;
    seekSlider_->setRange(0, 0);
    seekSlider_->setEnabled(false);
    timeLabel_->setText(QStringLiteral("00:00"));
    durationLabel_->setText(QStringLiteral("00:00"));
    updateQueueCount();
    updateTrackDisplay();
    setStatus(QStringLiteral("Очередь очищена"));
}

void AudioPlayerDialog::updatePosition(qint64 position) {
    if (!seeking_) {
        const qint64 bounded = std::clamp<qint64>(
            position, 0, std::numeric_limits<int>::max());
        const QSignalBlocker blocker(seekSlider_);
        seekSlider_->setValue(static_cast<int>(bounded));
    }
    timeLabel_->setText(formatTime(position));
}

void AudioPlayerDialog::updateDuration(qint64 duration) {
    durationMs_ = std::max<qint64>(0, duration);
    seekSlider_->setRange(
        0, static_cast<int>(std::min<qint64>(
            durationMs_, std::numeric_limits<int>::max())));
    seekSlider_->setEnabled(durationMs_ > 0);
    durationLabel_->setText(formatTime(durationMs_));
}

void AudioPlayerDialog::updatePlaybackState(QMediaPlayer::PlaybackState state) {
    const bool playing = state == QMediaPlayer::PlayingState;
    playButton_->setText(playing ? QStringLiteral("Ⅱ") : QStringLiteral("▶"));
    playButton_->setAccessibleName(playing
        ? QStringLiteral("Пауза")
        : QStringLiteral("Воспроизвести"));
    if (playing) setStatus(QStringLiteral("Воспроизведение"));
    else if (state == QMediaPlayer::PausedState) setStatus(QStringLiteral("Пауза"));
    else if (state == QMediaPlayer::StoppedState && currentIndex_ >= 0) {
        // Keep explicit error and end-of-queue messages intact.
    }
}

void AudioPlayerDialog::updateQueueCount() {
    queueCount_->setText(QStringLiteral("%1 tracks").arg(tracks_.size()));
}

void AudioPlayerDialog::updateTrackDisplay() {
    const int displayIndex = currentIndex_ >= 0
        ? currentIndex_
        : playlist_->currentRow();
    if (displayIndex >= 0 && displayIndex < tracks_.size()) {
        const QFileInfo info(tracks_.at(displayIndex).toLocalFile());
        trackTitle_->setText(info.completeBaseName());
        trackSubtitle_->setText(info.absoluteFilePath());
        return;
    }
    trackTitle_->setText(QStringLiteral("Ничего не выбрано"));
    trackSubtitle_->setText(QStringLiteral("Добавь аудиофайлы или перетащи их в окно"));
}

void AudioPlayerDialog::setStatus(const QString& message) {
    statusLabel_->setText(message);
}

QString AudioPlayerDialog::formatTime(qint64 milliseconds) {
    const qint64 seconds = std::max<qint64>(0, milliseconds / 1000);
    const qint64 hours = seconds / 3600;
    const qint64 minutes = (seconds % 3600) / 60;
    const qint64 remainder = seconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(remainder, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(minutes)
        .arg(remainder, 2, 10, QLatin1Char('0'));
}

void AudioPlayerDialog::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
    else event->ignore();
}

void AudioPlayerDialog::dropEvent(QDropEvent* event) {
    QStringList paths;
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) paths.append(url.toLocalFile());
    }
    addFiles(paths);
    event->acceptProposedAction();
}

} // namespace ventu
