#include "music_player.h"

#include <iostream>

MusicPlayer::MusicPlayer(SDL2pp::Mixer& mixer): mixer(mixer) {}

void MusicPlayer::play(const std::string& relative_path) {
    if (relative_path == current) {
        return;
    }
    
    current = relative_path;

    try {
        auto it = tracks.find(relative_path);
        if (it == tracks.end()) {
            const std::string full = std::string(ASSETS_PATH) + "/" + relative_path;
            it = tracks.emplace(relative_path, SDL2pp::Music(full)).first;
        }

        mixer.PlayMusic(it->second, -1);  // -1 = loop infinito
    } catch (const SDL2pp::Exception& e) {
        std::cerr << "No se pudo reproducir la musica '" << relative_path << "': " << e.what()
                  << '\n';
        mixer.HaltMusic();
    }
}

void MusicPlayer::set_volume(int volume) { mixer.SetMusicVolume(volume); }
