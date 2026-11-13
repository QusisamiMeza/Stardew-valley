#include "sound_manager.h"

SDL2pp::Chunk& SoundManager::load(const std::string& relative_path) {
    auto it = chunks.find(relative_path);
    if (it != chunks.end()) {
        return it->second;
    }

    const std::string full = std::string(ASSETS_PATH) + "/" + relative_path;
    return chunks.emplace(relative_path, SDL2pp::Chunk(full)).first->second;
}
