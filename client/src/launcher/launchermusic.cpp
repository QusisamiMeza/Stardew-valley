#include "launchermusic.h"

#include <QUrl>

namespace {
constexpr float MENU_VOLUME = 0.5f;  // 0.0 a 1.0
}

LauncherMusic::LauncherMusic(const QString& path) {
    output.setVolume(MENU_VOLUME);
    player.setAudioOutput(&output);
    player.setSource(QUrl::fromLocalFile(path));
    player.setLoops(QMediaPlayer::Infinite);
    player.play();
}
