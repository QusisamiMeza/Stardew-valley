#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

class SoundManager {
public:
    SoundManager() = default;

    // Carga el sonido una sola vez y despues devuelve el mismo
    SDL2pp::Chunk& load(const std::string& relative_path);

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

private:
    std::unordered_map<std::string, SDL2pp::Chunk> chunks;
};

#endif
