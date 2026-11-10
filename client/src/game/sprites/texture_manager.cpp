#include "texture_manager.h"

#include "../../constants.h"

TextureManager::TextureManager(SDL2pp::Renderer& renderer): renderer(renderer) {}

SDL2pp::Texture& TextureManager::load(const std::string& relative_path) {
    auto it = textures.find(relative_path);
    if (it != textures.end()) {
        return it->second;
    }

    const std::string full = std::string(ASSETS_PATH) + "/" + relative_path;
    return textures.emplace(relative_path, SDL2pp::Texture(renderer, full)).first->second;
}
