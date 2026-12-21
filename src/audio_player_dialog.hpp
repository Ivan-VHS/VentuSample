#pragma once

#include <QDialog>
#include <QMediaPlayer>
#include <QStringList>
#include <QUrl>
#include <QVector>

class QAudioOutput;
class QDragEnterEvent;
class QDropEvent;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QSlider;

namespace ventu {

class AudioPlayerDialog final : public QDialog {
    Q_OBJECT

public:
    explicit AudioPlayerDialog(QWidget* parent = nullptr);
    ~AudioPlayerDialog() override;
    void openAndPlayFile(const QString& path);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void buildUi();
    void addFiles(const QStringList& paths);
    void addAudioFolder();
    void openAudioFiles();
    void playAt(int index, bool startPlayback);
    void togglePlayback();
    void playPrevious();
    void playNext();
    void handleTrackEnd();
    void removeSelectedTrack();
    void clearQueue();
    void updatePosition(qint64 position);
    void updateDuration(qint64 duration);
    void updatePlaybackState(QMediaPlayer::PlaybackState state);
    void updateQueueCount();
    void updateTrackDisplay();
    void setStatus(const QString& message);
    static QString formatTime(qint64 milliseconds);

    QMediaPlayer* player_{};
    QAudioOutput* output_{};
    QListWidget* playlist_{};
    QSlider* seekSlider_{};
    QSlider* volumeSlider_{};
    QSlider* rateSlider_{};
    QLabel* trackTitle_{};
    QLabel* trackSubtitle_{};
    QLabel* timeLabel_{};
    QLabel* durationLabel_{};
    QLabel* statusLabel_{};
    QLabel* queueCount_{};
    QLabel* volumeValue_{};
    QLabel* rateValue_{};
    QPushButton* playButton_{};
    QPushButton* repeatButton_{};
    QPushButton* shuffleButton_{};
    QPushButton* muteButton_{};
    QVector<QUrl> tracks_;
    int currentIndex_{-1};
    int repeatMode_{0}; // 0 = off, 1 = repeat queue, 2 = repeat track
    qint64 durationMs_{0};
    bool shuffleEnabled_{false};
    bool seeking_{false};
};

} // namespace ventu
