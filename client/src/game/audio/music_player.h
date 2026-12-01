#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H

#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

class MusicPlayer {
public:
    explicit MusicPlayer(SDL2pp::Mixer& mixer);

    void play(const std::string& relative_path);
    void set_volume(int volume);

    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;

private:
    SDL2pp::Mixer& mixer;
    std::unordered_map<std::string, SDL2pp::Music> tracks;
    std::string current;
};

#endif
