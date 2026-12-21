#include "audio_player_widget.hpp"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QTemporaryDir>
#include <QTableWidget>

#include <cassert>

static bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) &&
           file.write(contents) == contents.size();
}

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    QTemporaryDir temporary;
    assert(temporary.isValid());

    const QString audioDirectory = temporary.filePath(QStringLiteral("audio"));
    assert(QDir().mkpath(audioDirectory));
    const QString first = QDir(audioDirectory).filePath(QStringLiteral("first take.wav"));
    const QString second = QDir(audioDirectory).filePath(QStringLiteral("second.mp3"));
    const QString unsupported = QDir(audioDirectory).filePath(QStringLiteral("notes.txt"));
    assert(writeFile(first, QByteArray("not decoded by this queue-only test")));
    assert(writeFile(second, QByteArray("not decoded by this queue-only test")));
    assert(writeFile(unsupported, QByteArray("plain text")));

    ventu::AudioPlayerWidget player;
    assert(player.enqueueFiles({first, second, unsupported, first}) == 2);
    const QStringList queued = player.queuedFiles();
    assert(queued.size() == 2);
    assert(QFileInfo(queued[0]).fileName() == QStringLiteral("first take.wav"));
    assert(QFileInfo(queued[1]).fileName() == QStringLiteral("second.mp3"));

    const QString playlistPath = temporary.filePath(QStringLiteral("test-list.m3u"));
    QString error;
    assert(player.savePlaylistToFile(playlistPath, &error));
    player.clearQueue();
    assert(player.queuedFiles().isEmpty());
    assert(player.loadPlaylistFromFile(playlistPath, &error));
    assert(player.queuedFiles() == queued);

    const QString remotePlaylist = temporary.filePath(QStringLiteral("remote.m3u"));
    assert(writeFile(remotePlaylist,
        QByteArray("#EXTM3U\nhttps://example.invalid/track.mp3\n")));
    const QStringList beforeRemoteLoad = player.queuedFiles();
    assert(!player.loadPlaylistFromFile(remotePlaylist, &error));
    assert(player.queuedFiles() == beforeRemoteLoad);

    auto* queue = player.findChild<QTableWidget*>(QStringLiteral("audioQueueTable"));
    assert(queue != nullptr);
    queue->selectRow(0);
    player.removeSelectedTrack();
    assert(player.queuedFiles().size() == 1);
    player.clearQueue();
    assert(player.queuedFiles().isEmpty());

    return 0;
}
