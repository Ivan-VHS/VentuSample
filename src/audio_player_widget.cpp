#include "audio_player_widget.hpp"

#include "native_dsp/ventu_audio.h"

#include <QAbstractItemView>
#include <QAudioDevice>
#include <QAudioOutput>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QStandardPaths>
#include <QStyle>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaDevices>
#include <QMediaMetaData>
#include <QMediaPlayer>
#include <QMessageBox>
#include <QMimeData>
#include <QRunnable>
#include <QSizePolicy>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QShortcut>
#include <QSlider>
#include <QTableWidget>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariant>
#include <QMetaObject>
#include <QTextStream>
#include <QStringConverter>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace ventu {
namespace {

constexpr int kMaximumQueueSize = 512;
constexpr int kMaximumDirectoryEntries = 10000;
constexpr int kSeekResolution = 100000;
constexpr int kMaximumWaveformColumns = 1800;
constexpr qint64 kRestartThresholdMs = 4000;

QString trackFilter() {
    return QStringLiteral(
        "Audio files (*.wav *.wave *.aif *.aiff *.flac *.mp3 *.ogg *.opus *.m4a *.aac *.wma);;"
        "WAV files (*.wav *.wave);;All files (*)");
}

QString displayName(const QString& path) {
    return QFileInfo(path).completeBaseName();
}

QString metadataText(const QMediaMetaData& metadata, QMediaMetaData::Key key) {
    const QVariant value = metadata.value(key);
    const QString direct = value.toString().trimmed();
    if (!direct.isEmpty()) return direct;
    return value.toStringList().join(QStringLiteral(", ")).trimmed();
}

} // namespace

WaveformView::WaveformView(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(132);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAccessibleName(QStringLiteral("Waveform preview"));
    setAccessibleDescription(
        QStringLiteral("PCM16 WAV min and max sample envelope. This display does not alter audio."));
}

void WaveformView::setEnvelope(std::vector<float> minimum,
                               std::vector<float> maximum) {
    if (minimum.size() != maximum.size()) {
        clearEnvelope();
        return;
    }
    minimum_ = std::move(minimum);
    maximum_ = std::move(maximum);
    update();
}

void WaveformView::clearEnvelope() {
    minimum_.clear();
    maximum_.clear();
    update();
}

void WaveformView::setPlayhead(double fraction) {
    if (!std::isfinite(fraction)) fraction = 0.0;
    playhead_ = std::clamp(fraction, 0.0, 1.0);
    update();
}

void WaveformView::setVisualColors(const QColor& surface, const QColor& accent,
                                   const QColor& muted) {
    surface_ = surface;
    accent_ = accent;
    muted_ = muted;
    update();
}

void WaveformView::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), surface_);

    const QRectF area = QRectF(rect()).adjusted(12.0, 12.0, -12.0, -12.0);
    painter.setPen(QPen(muted_, 1.0, Qt::DotLine));
    for (int line = 1; line < 4; ++line) {
        const qreal y = area.top() + area.height() * static_cast<qreal>(line) / 4.0;
        painter.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }
    painter.setPen(QPen(muted_.darker(130), 1.0));
    painter.drawLine(QPointF(area.left(), area.center().y()),
                     QPointF(area.right(), area.center().y()));

    if (minimum_.empty() || minimum_.size() != maximum_.size()) {
        painter.setPen(muted_);
        painter.drawText(area, Qt::AlignCenter,
                         QStringLiteral("WAVEFORM PREVIEW  /  PCM16 WAV"));
    } else {
        painter.setPen(QPen(accent_, 1.0, Qt::SolidLine, Qt::RoundCap));
        const qreal centerY = area.center().y();
        const qreal amplitude = area.height() * 0.46;
        const qreal step = area.width() /
            static_cast<qreal>(std::max<std::size_t>(1u, minimum_.size()));
        for (std::size_t index = 0u; index < minimum_.size(); ++index) {
            const qreal x = area.left() +
                (static_cast<qreal>(index) + 0.5) * step;
            const qreal low = centerY -
                static_cast<qreal>(maximum_[index]) * amplitude;
            const qreal high = centerY -
                static_cast<qreal>(minimum_[index]) * amplitude;
            painter.drawLine(QPointF(x, low), QPointF(x, high));
        }
    }

    const qreal playheadX = area.left() + area.width() * playhead_;
    painter.setPen(QPen(QColor("#FFFFFF"), 1.5));
    painter.drawLine(QPointF(playheadX, area.top()),
                     QPointF(playheadX, area.bottom()));
}

AudioPlayerWidget::AudioPlayerWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("audioPlayerSurface"));
    setAcceptDrops(true);

    player_ = new QMediaPlayer(this);
    audioOutput_ = new QAudioOutput(this);
    player_->setAudioOutput(audioOutput_);
    mediaDevices_ = new QMediaDevices(this);
    waveformPool_ = new QThreadPool(this);
    waveformPool_->setMaxThreadCount(1);
    waveformPool_->setExpiryTimeout(0);

    buildUi();
    audioOutput_->setVolume(static_cast<float>(volumeSlider_->value()) / 100.0f);
    refreshAudioDevices();

    connect(mediaDevices_, &QMediaDevices::audioOutputsChanged,
            this, &AudioPlayerWidget::refreshAudioDevices);
    connect(player_, &QMediaPlayer::playbackStateChanged,
            this, [this](QMediaPlayer::PlaybackState) { updatePlaybackState(); });
    connect(player_, &QMediaPlayer::positionChanged,
            this, &AudioPlayerWidget::updatePosition);
    connect(player_, &QMediaPlayer::durationChanged,
            this, &AudioPlayerWidget::updateDuration);
    connect(player_, &QMediaPlayer::metaDataChanged,
            this, &AudioPlayerWidget::updateMetadata);
    connect(player_, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::LoadedMedia ||
                    status == QMediaPlayer::BufferedMedia) {
                    updateMetadata();
                    appendStatus(QStringLiteral("READY  ") +
                                 QFileInfo(player_->source().toLocalFile()).fileName());
                } else if (status == QMediaPlayer::LoadingMedia) {
                    appendStatus(QStringLiteral("LOADING  ") +
                                 QFileInfo(player_->source().toLocalFile()).fileName());
                } else if (status == QMediaPlayer::EndOfMedia) {
                    playNext(true);
                } else if (status == QMediaPlayer::InvalidMedia) {
                    appendStatus(QStringLiteral("UNSUPPORTED OR INVALID MEDIA"));
                }
            });
    connect(player_, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error error, const QString& message) {
                if (error == QMediaPlayer::NoError) return;
                appendStatus(QStringLiteral("PLAYBACK ERROR  ") + message);
                statusLabel_->setText(message.isEmpty()
                    ? QStringLiteral("The media backend could not play this file.")
                    : message);
            });
    connect(seekSlider_, &QSlider::sliderMoved, this, [this](int value) {
        if (currentDuration_ <= 0) return;
        const qint64 target = static_cast<qint64>(
            static_cast<double>(currentDuration_) *
            static_cast<double>(value) / static_cast<double>(kSeekResolution));
        player_->setPosition(target);
    });
    connect(volumeSlider_, &QSlider::valueChanged, this, [this](int value) {
        audioOutput_->setVolume(static_cast<float>(value) / 100.0f);
        if (value > 0 && muted_) {
            muted_ = false;
            audioOutput_->setMuted(false);
            muteButton_->setText(QStringLiteral("MUTE"));
        }
    });
    connect(muteButton_, &QPushButton::clicked, this, [this] {
        muted_ = !muted_;
        audioOutput_->setMuted(muted_);
        muteButton_->setText(muted_ ? QStringLiteral("UNMUTE") : QStringLiteral("MUTE"));
    });
    connect(outputDeviceBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index < 0) return;
                const QAudioDevice device = outputDeviceBox_->itemData(index).value<QAudioDevice>();
                audioOutput_->setDevice(device);
                appendStatus(QStringLiteral("OUTPUT  ") + outputDeviceBox_->currentText());
            });
    connect(playbackRateBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                const double rate = playbackRateBox_->itemData(index).toDouble();
                player_->setPlaybackRate(rate);
            });
    updatePlaybackState();
    updateRepeatButton();
    updateShuffleButton();
}

AudioPlayerWidget::~AudioPlayerWidget() {
    ++waveformRequest_;
    if (waveformPool_) {
        waveformPool_->clear();
        waveformPool_->waitForDone();
    }
    if (player_) player_->stop();
}

void AudioPlayerWidget::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    auto* heading = new QHBoxLayout();
    auto* headingText = new QVBoxLayout();
    auto* title = new QLabel(QStringLiteral("PLAYBACK DECK"));
    title->setObjectName(QStringLiteral("brandTitle"));
    title->setStyleSheet(QStringLiteral("font-size: 17pt; font-weight: 800; letter-spacing: 1px;"));
    auto* subtitle = new QLabel(QStringLiteral(
        "LOCAL AUDIO PLAYER  /  PLAYLISTS  /  WAVEFORM PREVIEW"));
    subtitle->setObjectName(QStringLiteral("mutedText"));
    headingText->addWidget(title);
    headingText->addWidget(subtitle);
    heading->addLayout(headingText);
    heading->addStretch();
    auto* localBadge = new QLabel(QStringLiteral("LOCAL FILES  ·  NO UPLOAD"));
    localBadge->setObjectName(QStringLiteral("statusPill"));
    localBadge->setAlignment(Qt::AlignCenter);
    heading->addWidget(localBadge);
    root->addLayout(heading);

    auto* sourceBar = new QHBoxLayout();
    auto* addFilesButton = new QPushButton(QStringLiteral("＋  ADD FILES"));
    auto* addFolderButton = new QPushButton(QStringLiteral("ADD FOLDER"));
    auto* openPlaylistButton = new QPushButton(QStringLiteral("OPEN M3U"));
    auto* savePlaylistButton = new QPushButton(QStringLiteral("SAVE M3U"));
    auto* removeButton = new QPushButton(QStringLiteral("REMOVE"));
    auto* clearButton = new QPushButton(QStringLiteral("CLEAR"));
    addFilesButton->setObjectName(QStringLiteral("primaryButton"));
    for (auto* button : {addFilesButton, addFolderButton, openPlaylistButton,
                         savePlaylistButton, removeButton, clearButton}) {
        button->setMinimumHeight(40);
        sourceBar->addWidget(button);
    }
    sourceBar->addStretch();
    root->addLayout(sourceBar);

    auto* panels = new QHBoxLayout();
    panels->setSpacing(12);

    auto* queuePanel = new QGroupBox(QStringLiteral("PLAY QUEUE"));
    queuePanel->setObjectName(QStringLiteral("audioPlayerPanel"));
    auto* queueLayout = new QVBoxLayout(queuePanel);
    queueLayout->setContentsMargins(12, 18, 12, 12);
    queueLayout->setSpacing(8);
    queueTable_ = new QTableWidget(0, 3, queuePanel);
    queueTable_->setObjectName(QStringLiteral("audioQueueTable"));
    queueTable_->setHorizontalHeaderLabels({
        QStringLiteral("TRACK"), QStringLiteral("LENGTH"), QStringLiteral("FORMAT")
    });
    queueTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    queueTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    queueTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    queueTable_->verticalHeader()->setVisible(false);
    queueTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    queueTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    queueTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    queueTable_->setAlternatingRowColors(true);
    queueTable_->setShowGrid(false);
    queueTable_->setMinimumWidth(340);
    queueTable_->setAccessibleName(QStringLiteral("Audio playback queue"));
    queueLayout->addWidget(queueTable_);
    panels->addWidget(queuePanel, 5);

    auto* nowPanel = new QGroupBox(QStringLiteral("NOW PLAYING"));
    nowPanel->setObjectName(QStringLiteral("audioPlayerPanel"));
    auto* nowLayout = new QVBoxLayout(nowPanel);
    nowLayout->setContentsMargins(14, 18, 14, 14);
    nowLayout->setSpacing(10);
    trackTitle_ = new QLabel(QStringLiteral("Nothing is playing"));
    trackTitle_->setObjectName(QStringLiteral("heroTitle"));
    trackTitle_->setWordWrap(true);
    trackTitle_->setMinimumHeight(34);
    trackDetails_ = new QLabel(QStringLiteral("Choose audio files or drop them anywhere in this tab."));
    trackDetails_->setObjectName(QStringLiteral("mutedText"));
    trackDetails_->setWordWrap(true);
    waveform_ = new WaveformView(nowPanel);
    waveform_->setObjectName(QStringLiteral("audioWaveform"));
    nowLayout->addWidget(trackTitle_);
    nowLayout->addWidget(trackDetails_);
    nowLayout->addWidget(waveform_, 1);

    auto* transport = new QHBoxLayout();
    previousButton_ = new QPushButton(QStringLiteral("◀|"));
    playButton_ = new QPushButton(QStringLiteral("▶  PLAY"));
    stopButton_ = new QPushButton(QStringLiteral("■"));
    nextButton_ = new QPushButton(QStringLiteral("|▶"));
    repeatButton_ = new QPushButton(QStringLiteral("REPEAT OFF"));
    shuffleButton_ = new QPushButton(QStringLiteral("SHUFFLE OFF"));
    playButton_->setObjectName(QStringLiteral("primaryButton"));
    playButton_->setMinimumHeight(46);
    playButton_->setMinimumWidth(112);
    for (auto* button : {previousButton_, stopButton_, nextButton_,
                         repeatButton_, shuffleButton_}) {
        button->setMinimumHeight(42);
    }
    transport->addWidget(previousButton_);
    transport->addWidget(playButton_);
    transport->addWidget(stopButton_);
    transport->addWidget(nextButton_);
    transport->addStretch();
    transport->addWidget(shuffleButton_);
    transport->addWidget(repeatButton_);
    nowLayout->addLayout(transport);

    auto* timeline = new QHBoxLayout();
    elapsedLabel_ = new QLabel(QStringLiteral("00:00"));
    durationLabel_ = new QLabel(QStringLiteral("00:00"));
    elapsedLabel_->setObjectName(QStringLiteral("instrumentReadout"));
    durationLabel_->setObjectName(QStringLiteral("instrumentReadout"));
    seekSlider_ = new QSlider(Qt::Horizontal);
    seekSlider_->setRange(0, kSeekResolution);
    seekSlider_->setValue(0);
    seekSlider_->setObjectName(QStringLiteral("audioSeekSlider"));
    seekSlider_->setMinimumHeight(34);
    timeline->addWidget(elapsedLabel_);
    timeline->addWidget(seekSlider_, 1);
    timeline->addWidget(durationLabel_);
    nowLayout->addLayout(timeline);

    auto* soundRow = new QHBoxLayout();
    muteButton_ = new QPushButton(QStringLiteral("MUTE"));
    muteButton_->setMinimumHeight(38);
    volumeSlider_ = new QSlider(Qt::Horizontal);
    volumeSlider_->setRange(0, 100);
    volumeSlider_->setValue(80);
    volumeSlider_->setAccessibleName(QStringLiteral("Playback volume"));
    volumeSlider_->setMaximumWidth(190);
    outputDeviceBox_ = new QComboBox();
    outputDeviceBox_->setAccessibleName(QStringLiteral("Audio output device"));
    outputDeviceBox_->setMinimumHeight(38);
    playbackRateBox_ = new QComboBox();
    playbackRateBox_->setAccessibleName(QStringLiteral("Playback speed"));
    playbackRateBox_->addItem(QStringLiteral("0.75×"), 0.75);
    playbackRateBox_->addItem(QStringLiteral("1.00×"), 1.0);
    playbackRateBox_->addItem(QStringLiteral("1.25×"), 1.25);
    playbackRateBox_->addItem(QStringLiteral("1.50×"), 1.5);
    playbackRateBox_->addItem(QStringLiteral("2.00×"), 2.0);
    playbackRateBox_->setCurrentIndex(1);
    soundRow->addWidget(new QLabel(QStringLiteral("VOLUME")));
    soundRow->addWidget(volumeSlider_);
    soundRow->addWidget(muteButton);
    soundRow->addSpacing(12);
    soundRow->addWidget(new QLabel(QStringLiteral("OUTPUT")));
    soundRow->addWidget(outputDeviceBox_, 1);
    soundRow->addWidget(new QLabel(QStringLiteral("SPEED")));
    soundRow->addWidget(playbackRateBox_);
    nowLayout->addLayout(soundRow);

    statusLabel_ = new QLabel(QStringLiteral(
        "READY  ·  Local playback through the selected system output"));
    statusLabel_->setObjectName(QStringLiteral("mutedText"));
    statusLabel_->setWordWrap(true);
    nowLayout->addWidget(statusLabel_);
    panels->addWidget(nowPanel, 7);
    root->addLayout(panels, 1);

    connect(addFilesButton, &QPushButton::clicked, this, &AudioPlayerWidget::openFiles);
    connect(addFolderButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getExistingDirectory(
            this, QStringLiteral("Add audio folder"),
            QStandardPaths::writableLocation(QStandardPaths::MusicLocation));
        if (!path.isEmpty()) addDirectory(path);
    });
    connect(openPlaylistButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Open playlist"),
            QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
            QStringLiteral("M3U playlists (*.m3u *.m3u8)"));
        if (path.isEmpty()) return;
        QString error;
        if (!loadPlaylistFromFile(path, &error))
            QMessageBox::warning(this, QStringLiteral("Playlist not loaded"), error);
    });
    connect(savePlaylistButton, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Save playlist"),
            QStandardPaths::writableLocation(QStandardPaths::MusicLocation) +
                QStringLiteral("/Ventu playlist.m3u"),
            QStringLiteral("M3U playlist (*.m3u)"));
        if (path.isEmpty()) return;
        QString error;
        if (!savePlaylistToFile(path, &error))
            QMessageBox::warning(this, QStringLiteral("Playlist not saved"), error);
        else
            appendStatus(QStringLiteral("PLAYLIST SAVED  ") + QFileInfo(path).fileName());
    });
    connect(removeButton, &QPushButton::clicked,
            this, &AudioPlayerWidget::removeSelectedTrack);
    connect(clearButton, &QPushButton::clicked, this, &AudioPlayerWidget::clearQueue);
    connect(queueTable_, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int) { startTrack(row); });
    connect(queueTable_, &QTableWidget::currentCellChanged, this,
            [this](int row, int, int, int) {
                if (row >= 0 && row != currentIndex_) {
                    const QString path = queueTable_->item(row, 0)->data(Qt::UserRole).toString();
                    trackTitle_->setText(displayName(path));
                    trackDetails_->setText(QFileInfo(path).fileName());
                }
            });
    connect(previousButton_, &QPushButton::clicked,
            this, &AudioPlayerWidget::playPrevious);
    connect(playButton_, &QPushButton::clicked,
            this, &AudioPlayerWidget::togglePlayback);
    connect(stopButton_, &QPushButton::clicked, this, [this] {
        player_->stop();
        player_->setPosition(0);
        updatePosition(0);
    });
    connect(nextButton_, &QPushButton::clicked,
            this, [this] { playNext(false); });
    connect(repeatButton_, &QPushButton::clicked, this, [this] {
        switch (repeatMode_) {
        case RepeatMode::Off: repeatMode_ = RepeatMode::All; break;
        case RepeatMode::All: repeatMode_ = RepeatMode::One; break;
        case RepeatMode::One: repeatMode_ = RepeatMode::Off; break;
        }
        updateRepeatButton();
    });
    connect(shuffleButton_, &QPushButton::clicked, this, [this] {
        shuffleEnabled_ = !shuffleEnabled_;
        updateShuffleButton();
    });

    const auto addShortcut = [this](const QKeySequence& sequence, auto callback) {
        auto* shortcut = new QShortcut(sequence, this);
        shortcut->setContext(Qt::WidgetWithChildrenShortcut);
        connect(shortcut, &QShortcut::activated, this, callback);
    };
    addShortcut(QKeySequence(Qt::Key_Space), [this] { togglePlayback(); });
    addShortcut(QKeySequence(Qt::CTRL | Qt::Key_O), [this] { openFiles(); });
    addShortcut(QKeySequence(Qt::Key_Delete), [this] { removeSelectedTrack(); });
    addShortcut(QKeySequence(Qt::Key_Left), [this] {
        player_->setPosition(std::max<qint64>(0, player_->position() - 5000));
    });
    addShortcut(QKeySequence(Qt::Key_Right), [this] {
        player_->setPosition(std::min(player_->duration(), player_->position() + 5000));
    });
}

bool AudioPlayerWidget::isSupportedAudioFile(const QString& path) {
    const QString extension = QFileInfo(path).suffix().toLower();
    static const QStringList supported{
        QStringLiteral("wav"), QStringLiteral("wave"), QStringLiteral("aif"),
        QStringLiteral("aiff"), QStringLiteral("flac"), QStringLiteral("mp3"),
        QStringLiteral("ogg"), QStringLiteral("opus"), QStringLiteral("m4a"),
        QStringLiteral("aac"), QStringLiteral("wma")
    };
    return supported.contains(extension);
}

int AudioPlayerWidget::enqueueFiles(const QStringList& files, bool playImmediately) {
    int added = 0;
    int firstAvailableRow = -1;
    for (const QString& candidate : files) {
        if (queueTable_->rowCount() >= kMaximumQueueSize) break;
        const QFileInfo info(candidate);
        if (!info.exists() || !info.isFile() || !isSupportedAudioFile(candidate)) continue;
        QString path = info.canonicalFilePath();
        if (path.isEmpty()) path = info.absoluteFilePath();
        int existingRow = -1;
        for (int row = 0; row < queueTable_->rowCount(); ++row) {
            if (queueTable_->item(row, 0)->data(Qt::UserRole).toString() == path) {
                existingRow = row;
                break;
            }
        }
        if (existingRow >= 0) {
            if (firstAvailableRow < 0) firstAvailableRow = existingRow;
            continue;
        }

        const int row = queueTable_->rowCount();
        queueTable_->insertRow(row);
        auto* title = new QTableWidgetItem(displayName(path));
        title->setData(Qt::UserRole, path);
        title->setToolTip(path);
        queueTable_->setItem(row, 0, title);
        queueTable_->setItem(row, 1, new QTableWidgetItem(QStringLiteral("—")));
        queueTable_->setItem(row, 2, new QTableWidgetItem(info.suffix().toUpper()));
        if (firstAvailableRow < 0) firstAvailableRow = row;
        ++added;
    }
    if (added > 0) {
        appendStatus(QStringLiteral("QUEUE  %1 track(s) added  ·  %2 total")
            .arg(added).arg(queueTable_->rowCount()));
    }
    if (playImmediately && firstAvailableRow >= 0) startTrack(firstAvailableRow);
    updatePlaybackState();
    return added;
}

QStringList AudioPlayerWidget::queuedFiles() const {
    QStringList files;
    files.reserve(queueTable_->rowCount());
    for (int row = 0; row < queueTable_->rowCount(); ++row)
        files.push_back(queueTable_->item(row, 0)->data(Qt::UserRole).toString());
    return files;
}

bool AudioPlayerWidget::savePlaylistToFile(const QString& path, QString* error) const {
    if (path.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("Choose a playlist file path.");
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) *error = file.errorString();
        return false;
    }
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << "#EXTM3U\n";
    const QDir baseDirectory = QFileInfo(path).absoluteDir();
    for (int row = 0; row < queueTable_->rowCount(); ++row) {
        const QString source = queueTable_->item(row, 0)->data(Qt::UserRole).toString();
        const QFileInfo info(source);
        if (!info.exists() || !info.isFile()) continue;
        stream << "#EXTINF:-1," << info.completeBaseName() << "\n";
        stream << baseDirectory.relativeFilePath(info.absoluteFilePath()) << "\n";
    }
    stream.flush();
    if (stream.status() != QTextStream::Ok) {
        file.cancelWriting();
        if (error) *error = QStringLiteral("Could not encode the playlist.");
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool AudioPlayerWidget::loadPlaylistFromFile(const QString& path, QString* error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    constexpr qint64 maximumPlaylistBytes = 1024 * 1024;
    if (file.size() > maximumPlaylistBytes) {
        if (error) *error = QStringLiteral("Playlist exceeds the 1 MiB safety limit.");
        return false;
    }
    const QString contents = QString::fromUtf8(file.readAll());
    const QStringList lines = contents.split(QRegularExpression(QStringLiteral("[\\r\\n]+")),
                                               Qt::SkipEmptyParts);
    if (lines.size() > kMaximumQueueSize * 2 + 1) {
        if (error) *error = QStringLiteral("Playlist contains too many entries.");
        return false;
    }

    const QDir baseDirectory = QFileInfo(path).absoluteDir();
    QStringList files;
    files.reserve(std::min(lines.size(), kMaximumQueueSize));
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;
        if (line.size() > 4096 || line.startsWith(QStringLiteral("http://"),
                                                   Qt::CaseInsensitive) ||
            line.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)) {
            if (error) *error = QStringLiteral("Only bounded local playlist paths are supported.");
            return false;
        }
        const QString resolved = QFileInfo(line).isAbsolute()
            ? line : baseDirectory.filePath(line);
        const QFileInfo entry(resolved);
        if (entry.exists() && entry.isFile() && isSupportedAudioFile(resolved))
            files.push_back(resolved);
        if (files.size() >= kMaximumQueueSize) break;
    }
    if (files.isEmpty()) {
        if (error) *error = QStringLiteral("No supported local audio files were found in the playlist.");
        return false;
    }
    clearQueue();
    enqueueFiles(files);
    appendStatus(QStringLiteral("PLAYLIST LOADED  ") + QFileInfo(path).fileName());
    return true;
}

void AudioPlayerWidget::openFiles() {
    const QStringList files = QFileDialog::getOpenFileNames(
        this, QStringLiteral("Add audio files"),
        QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
        trackFilter());
    if (!files.isEmpty()) enqueueFiles(files);
}

void AudioPlayerWidget::addDirectory(const QString& directory) {
    QStringList files;
    const int remainingSlots = kMaximumQueueSize - queueTable_->rowCount();
    QDirIterator iterator(directory, QDir::Files | QDir::Readable,
                           QDirIterator::Subdirectories);
    int scannedEntries = 0;
    while (iterator.hasNext() && files.size() < remainingSlots &&
           scannedEntries < kMaximumDirectoryEntries) {
        const QString path = iterator.next();
        ++scannedEntries;
        if (isSupportedAudioFile(path)) files.push_back(path);
    }
    std::sort(files.begin(), files.end(), [](const QString& left, const QString& right) {
        return QString::compare(left, right, Qt::CaseInsensitive) < 0;
    });
    const int added = enqueueFiles(files);
    if (scannedEntries >= kMaximumDirectoryEntries && iterator.hasNext()) {
        appendStatus(QStringLiteral("FOLDER SCAN LIMITED  ·  first %1 entries inspected")
            .arg(kMaximumDirectoryEntries));
    } else if (added == 0) {
        appendStatus(QStringLiteral("NO SUPPORTED AUDIO FILES FOUND"));
    }
}

void AudioPlayerWidget::startTrack(int row) {
    if (row < 0 || row >= queueTable_->rowCount()) return;
    currentIndex_ = row;
    queueTable_->selectRow(row);
    const QString path = queueTable_->item(row, 0)->data(Qt::UserRole).toString();
    trackTitle_->setText(displayName(path));
    trackDetails_->setText(QFileInfo(path).fileName());
    currentDuration_ = 0;
    durationLabel_->setText(QStringLiteral("00:00"));
    elapsedLabel_->setText(QStringLiteral("00:00"));
    seekSlider_->setValue(0);
    player_->setSource(QUrl::fromLocalFile(path));
    loadWaveform(path);
    player_->play();
    updatePlaybackState();
}

void AudioPlayerWidget::togglePlayback() {
    if (player_->playbackState() == QMediaPlayer::PlayingState) {
        player_->pause();
        return;
    }
    if (currentIndex_ < 0 && queueTable_->rowCount() > 0) {
        startTrack(0);
        return;
    }
    if (player_->source().isEmpty() && currentIndex_ >= 0) {
        startTrack(currentIndex_);
        return;
    }
    player_->play();
}

void AudioPlayerWidget::playPrevious() {
    if (currentIndex_ < 0) {
        if (queueTable_->rowCount() > 0) startTrack(0);
        return;
    }
    if (player_->position() > kRestartThresholdMs) {
        player_->setPosition(0);
        return;
    }
    const int previous = currentIndex_ > 0
        ? currentIndex_ - 1
        : (repeatMode_ == RepeatMode::All ? queueTable_->rowCount() - 1 : 0);
    startTrack(previous);
}

int AudioPlayerWidget::chooseNextIndex() const {
    const int count = queueTable_->rowCount();
    if (count <= 0) return -1;
    if (shuffleEnabled_ && count > 1) {
        int candidate = currentIndex_;
        for (int attempt = 0; attempt < 8 && candidate == currentIndex_; ++attempt)
            candidate = QRandomGenerator::global()->bounded(count);
        if (candidate != currentIndex_) return candidate;
    }
    const int sequential = currentIndex_ + 1;
    if (sequential < count) return sequential;
    return repeatMode_ == RepeatMode::All ? 0 : -1;
}

void AudioPlayerWidget::playNext(bool naturalEnd) {
    if (queueTable_->rowCount() == 0) return;
    if (naturalEnd && repeatMode_ == RepeatMode::One && currentIndex_ >= 0) {
        player_->setPosition(0);
        player_->play();
        return;
    }
    const int next = chooseNextIndex();
    if (next < 0) {
        player_->stop();
        player_->setPosition(0);
        updatePosition(0);
        appendStatus(QStringLiteral("QUEUE FINISHED"));
        return;
    }
    startTrack(next);
}

void AudioPlayerWidget::updatePlaybackState() {
    const bool playing = player_->playbackState() == QMediaPlayer::PlayingState;
    playButton_->setText(playing ? QStringLiteral("Ⅱ  PAUSE") : QStringLiteral("▶  PLAY"));
    playButton_->setEnabled(queueTable_->rowCount() > 0 || !player_->source().isEmpty());
    stopButton_->setEnabled(player_->playbackState() != QMediaPlayer::StoppedState);
}

void AudioPlayerWidget::updatePosition(qint64 position) {
    if (currentDuration_ > 0) {
        const double ratio = std::clamp(static_cast<double>(position) /
                                         static_cast<double>(currentDuration_), 0.0, 1.0);
        if (!seekSlider_->isSliderDown())
            seekSlider_->setValue(static_cast<int>(std::lround(ratio * kSeekResolution)));
        waveform_->setPlayhead(ratio);
    }
    elapsedLabel_->setText(formatTime(position));
}

void AudioPlayerWidget::updateDuration(qint64 duration) {
    currentDuration_ = std::max<qint64>(0, duration);
    durationLabel_->setText(formatTime(currentDuration_));
    if (currentIndex_ >= 0 && currentIndex_ < queueTable_->rowCount())
        updateCurrentRowDuration(currentDuration_);
    updatePosition(player_->position());
}

void AudioPlayerWidget::updateCurrentRowDuration(qint64 duration) {
    if (currentIndex_ < 0 || currentIndex_ >= queueTable_->rowCount()) return;
    queueTable_->item(currentIndex_, 1)->setText(formatTime(duration));
}

void AudioPlayerWidget::updateMetadata() {
    if (currentIndex_ < 0 || currentIndex_ >= queueTable_->rowCount()) return;
    const QString path = queueTable_->item(currentIndex_, 0)->data(Qt::UserRole).toString();
    const QMediaMetaData metadata = player_->metaData();
    const QString title = metadataText(metadata, QMediaMetaData::Title);
    const QString artist = metadataText(metadata, QMediaMetaData::ContributingArtist);
    const QString album = metadataText(metadata, QMediaMetaData::AlbumTitle);

    trackTitle_->setText(title.isEmpty() ? displayName(path) : title);
    QStringList details;
    if (!artist.isEmpty()) details.push_back(artist);
    if (!album.isEmpty()) details.push_back(album);
    details.push_back(QFileInfo(path).suffix().toUpper());
    trackDetails_->setText(details.join(QStringLiteral("  ·  ")));
}

void AudioPlayerWidget::refreshAudioDevices() {
    const QByteArray previousDeviceId = audioOutput_->device().id();
    int restoredIndex = 0;
    outputDeviceBox_->blockSignals(true);
    outputDeviceBox_->clear();
    outputDeviceBox_->addItem(QStringLiteral("System default"),
                              QVariant::fromValue(QAudioDevice{}));
    const QList<QAudioDevice> outputs = QMediaDevices::audioOutputs();
    for (const QAudioDevice& device : outputs) {
        outputDeviceBox_->addItem(device.description(), QVariant::fromValue(device));
        if (!previousDeviceId.isEmpty() && device.id() == previousDeviceId)
            restoredIndex = outputDeviceBox_->count() - 1;
    }
    outputDeviceBox_->setCurrentIndex(restoredIndex);
    outputDeviceBox_->blockSignals(false);
    audioOutput_->setDevice(outputDeviceBox_->itemData(restoredIndex).value<QAudioDevice>());
}

void AudioPlayerWidget::loadWaveform(const QString& path) {
    ++waveformRequest_;
    waveformPool_->clear();
    waveform_->clearEnvelope();
    waveform_->setPlayhead(0.0);
    if (QFileInfo(path).suffix().compare(QStringLiteral("wav"), Qt::CaseInsensitive) != 0 &&
        QFileInfo(path).suffix().compare(QStringLiteral("wave"), Qt::CaseInsensitive) != 0) {
        return;
    }

    const std::uint64_t request = waveformRequest_;
    const QPointer<AudioPlayerWidget> guard(this);
    waveformPool_->start(QRunnable::create([guard, path, request] {
        ventu_audio_buffer audio{};
        const QByteArray nativePath = QFile::encodeName(path);
        std::vector<float> minimum;
        std::vector<float> maximum;

        if (ventu_audio_load_wav(nativePath.constData(), &audio) == 0) {
            const std::size_t columns = std::min<std::size_t>(
                static_cast<std::size_t>(kMaximumWaveformColumns), audio.frames);
            if (columns > 0u) {
                minimum.resize(columns);
                maximum.resize(columns);
                if (ventu_audio_build_waveform(&audio, columns,
                                               minimum.data(), maximum.data()) != 0) {
                    minimum.clear();
                    maximum.clear();
                }
            }
        }
        ventu_audio_free(&audio);

        if (!guard) return;
        QMetaObject::invokeMethod(guard.data(), [guard, request,
                                          minimum = std::move(minimum),
                                          maximum = std::move(maximum)]() mutable {
            if (!guard || request != guard->waveformRequest_) return;
            if (minimum.empty() || minimum.size() != maximum.size()) {
                guard->appendStatus(QStringLiteral(
                    "WAVEFORM PREVIEW UNAVAILABLE  ·  WAV decode bounds or format not supported"));
                return;
            }
            guard->waveform_->setEnvelope(std::move(minimum), std::move(maximum));
        }, Qt::QueuedConnection);
    }));
}

void AudioPlayerWidget::updateRepeatButton() {
    switch (repeatMode_) {
    case RepeatMode::Off:
        repeatButton_->setText(QStringLiteral("REPEAT OFF"));
        repeatButton_->setProperty("active", false);
        break;
    case RepeatMode::All:
        repeatButton_->setText(QStringLiteral("REPEAT ALL"));
        repeatButton_->setProperty("active", true);
        break;
    case RepeatMode::One:
        repeatButton_->setText(QStringLiteral("REPEAT ONE"));
        repeatButton_->setProperty("active", true);
        break;
    }
    repeatButton_->style()->unpolish(repeatButton_);
    repeatButton_->style()->polish(repeatButton_);
}

void AudioPlayerWidget::updateShuffleButton() {
    shuffleButton_->setText(shuffleEnabled_
        ? QStringLiteral("SHUFFLE ON") : QStringLiteral("SHUFFLE OFF"));
    shuffleButton_->setProperty("active", shuffleEnabled_);
    shuffleButton_->style()->unpolish(shuffleButton_);
    shuffleButton_->style()->polish(shuffleButton_);
}

void AudioPlayerWidget::removeSelectedTrack() {
    const int row = queueTable_->currentRow();
    if (row < 0 || row >= queueTable_->rowCount()) return;
    if (row == currentIndex_) {
        player_->stop();
        player_->setSource(QUrl{});
        currentIndex_ = -1;
        currentDuration_ = 0;
        ++waveformRequest_;
        waveformPool_->clear();
        waveform_->clearEnvelope();
        trackTitle_->setText(QStringLiteral("Nothing is playing"));
        trackDetails_->setText(QStringLiteral("Choose another track from the queue."));
    } else if (row < currentIndex_) {
        --currentIndex_;
    }
    queueTable_->removeRow(row);
    updatePlaybackState();
}

void AudioPlayerWidget::clearQueue() {
    player_->stop();
    player_->setSource(QUrl{});
    currentIndex_ = -1;
    currentDuration_ = 0;
    ++waveformRequest_;
    waveformPool_->clear();
    waveform_->clearEnvelope();
    queueTable_->setRowCount(0);
    seekSlider_->setValue(0);
    elapsedLabel_->setText(QStringLiteral("00:00"));
    durationLabel_->setText(QStringLiteral("00:00"));
    trackTitle_->setText(QStringLiteral("Nothing is playing"));
    trackDetails_->setText(QStringLiteral("Choose audio files or drop them anywhere in this tab."));
    updatePlaybackState();
    appendStatus(QStringLiteral("QUEUE CLEARED"));
}

void AudioPlayerWidget::setVisualTheme(const QColor& surface, const QColor& accent,
                                       const QColor& muted) {
    waveform_->setVisualColors(surface, accent, muted);
    const QString page = surface.name();
    const QString signal = accent.name();
    const QString secondary = muted.name();
    setStyleSheet(QStringLiteral(R"QSS(
        QGroupBox#audioPlayerPanel {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %1, stop:1 #0A0809);
            border: 1px solid %3;
            border-left: 3px solid %2;
            border-bottom: 2px solid #050405;
            border-radius: 10px;
            margin-top: 12px;
            padding: 16px 12px 12px;
            font-weight: 700;
        }
        QGroupBox#audioPlayerPanel::title {
            color: %3; left: 12px; padding: 0 6px;
        }
        QTableWidget#audioQueueTable {
            background: %1;
            alternate-background-color: #1A1113;
            color: #FFFFFF;
            border: 1px solid %3;
            border-radius: 7px;
            selection-background-color: %2;
            selection-color: #FFFFFF;
            gridline-color: #392B2E;
        }
        QTableWidget#audioQueueTable::item {
            padding: 7px 8px;
            border-bottom: 1px solid #302326;
        }
        QTableWidget#audioQueueTable::item:selected {
            background: %2;
            color: #FFFFFF;
        }
        QPushButton[active="true"] {
            background: %2;
            color: #FFFFFF;
            border: 1px solid %2;
        }
        QWidget#audioWaveform {
            border: 1px solid %3;
            border-radius: 8px;
        }
        QSlider#audioSeekSlider::groove:horizontal {
            height: 7px; background: #2A1A1D;
            border: 1px solid %3; border-radius: 4px;
        }
        QSlider#audioSeekSlider::sub-page:horizontal {
            background: %2; border-radius: 3px;
        }
        QSlider#audioSeekSlider::handle:horizontal {
            width: 16px; margin: -6px 0;
            background: #FFFFFF; border: 2px solid %2; border-radius: 8px;
        }
    )QSS").arg(page, signal, secondary));
}

void AudioPlayerWidget::appendStatus(const QString& message) {
    statusLabel_->setText(message);
}

QString AudioPlayerWidget::formatTime(qint64 milliseconds) {
    if (milliseconds < 0) milliseconds = 0;
    const qint64 totalSeconds = milliseconds / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds / 60) % 60;
    const qint64 seconds = totalSeconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(totalSeconds / 60, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

void AudioPlayerWidget::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
    else QWidget::dragEnterEvent(event);
}

void AudioPlayerWidget::dropEvent(QDropEvent* event) {
    if (!event->mimeData()->hasUrls()) {
        QWidget::dropEvent(event);
        return;
    }
    QStringList files;
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile()) continue;
        const QString path = url.toLocalFile();
        if (QFileInfo(path).isDir()) addDirectory(path);
        else files.push_back(path);
    }
    if (!files.isEmpty()) enqueueFiles(files);
    event->acceptProposedAction();
}

} // namespace ventu
