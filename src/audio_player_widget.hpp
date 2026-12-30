#pragma once

#include <QColor>
#include <QStringList>
#include <QWidget>

#include <cstdint>
#include <vector>

class QAudioOutput;
class QDragEnterEvent;
class QDropEvent;
class QComboBox;
class QLabel;
class QMediaDevices;
class QPaintEvent;
class QMediaPlayer;
class QPushButton;
class QSlider;
class QTableWidget;
class QThreadPool;

namespace ventu {

class WaveformView final : public QWidget {
    Q_OBJECT
public:
    explicit WaveformView(QWidget* parent = nullptr);

    void setEnvelope(std::vector<float> minimum, std::vector<float> maximum);
    void clearEnvelope();
    void setPlayhead(double fraction);
    void setVisualColors(const QColor& surface, const QColor& accent,
                         const QColor& muted);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<float> minimum_;
    std::vector<float> maximum_;
    QColor surface_{"#160D0F"};
    QColor accent_{"#E95D5B"};
    QColor muted_{"#A98C8C"};
    double playhead_{0.0};
};

class AudioPlayerWidget final : public QWidget {
    Q_OBJECT
public:
    explicit AudioPlayerWidget(QWidget* parent = nullptr);
    ~AudioPlayerWidget() override;

    int enqueueFiles(const QStringList& files, bool playImmediately = false);
    void openFiles();
    QStringList queuedFiles() const;
    bool savePlaylistToFile(const QString& path, QString* error = nullptr) const;
    bool loadPlaylistFromFile(const QString& path, QString* error = nullptr);
    void removeSelectedTrack();
    void clearQueue();
    void setVisualTheme(const QColor& surface, const QColor& accent,
                        const QColor& muted);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    enum class RepeatMode { Off, All, One };

    static bool isSupportedAudioFile(const QString& path);
    static QString formatTime(qint64 milliseconds);

    void buildUi();
    void addDirectory(const QString& directory);
    void startTrack(int row);
    void togglePlayback();
    void playPrevious();
    void playNext(bool naturalEnd = false);
    void updatePlaybackState();
    void updatePosition(qint64 position);
    void updateDuration(qint64 duration);
    void updateMetadata();
    void updateCurrentRowDuration(qint64 duration);
    void refreshAudioDevices();
    void loadWaveform(const QString& path);
    void updateRepeatButton();
    void updateShuffleButton();
    int chooseNextIndex() const;
    void appendStatus(const QString& message);

    QMediaPlayer* player_{};
    QAudioOutput* audioOutput_{};
    QMediaDevices* mediaDevices_{};
    QTableWidget* queueTable_{};
    WaveformView* waveform_{};
    QLabel* trackTitle_{};
    QLabel* trackDetails_{};
    QLabel* statusLabel_{};
    QLabel* elapsedLabel_{};
    QLabel* durationLabel_{};
    QPushButton* playButton_{};
    QPushButton* previousButton_{};
    QPushButton* nextButton_{};
    QPushButton* stopButton_{};
    QPushButton* repeatButton_{};
    QPushButton* shuffleButton_{};
    QPushButton* muteButton_{};
    QSlider* seekSlider_{};
    QSlider* volumeSlider_{};
    QComboBox* outputDeviceBox_{};
    QComboBox* playbackRateBox_{};
    QThreadPool* waveformPool_{};
    RepeatMode repeatMode_{RepeatMode::Off};
    bool shuffleEnabled_{false};
    bool muted_{false};
    int currentIndex_{-1};
    std::uint64_t waveformRequest_{0};
    qint64 currentDuration_{0};
};

} // namespace ventu
