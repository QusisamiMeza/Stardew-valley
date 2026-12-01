#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H

#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

class MusicPlayer {
public:
    explicit MusicPlayer(SDL2pp::Mixer& mixer);

    // Reproduce en loop esa musica si no es la que ya suena
    void play(const std::string& relative_path);
    // Volumen de 0 a MIX_MAX_VOLUME
    void set_volume(int volume);

    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;

private:
    SDL2pp::Mixer& mixer;
    std::unordered_map<std::string, SDL2pp::Music> tracks;
    std::string current;
};

#endif
