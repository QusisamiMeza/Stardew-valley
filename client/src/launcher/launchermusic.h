#ifndef LAUNCHERMUSIC_H
#define LAUNCHERMUSIC_H

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QString>

class LauncherMusic {
public:
    explicit LauncherMusic(const QString& path);

private:
    QAudioOutput output;
    QMediaPlayer player;
};

#endif  // LAUNCHERMUSIC_H
