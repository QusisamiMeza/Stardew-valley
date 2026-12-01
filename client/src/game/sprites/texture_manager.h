#ifndef TEXTURE_MANAGER_H
#define TEXTURE_MANAGER_H

#include <string>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

class TextureManager {
public:
    explicit TextureManager(SDL2pp::Renderer& renderer);

    // Carga la textura una sola vez y despues devuelve la misma
    SDL2pp::Texture& load(const std::string& relative_path);

    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

private:
    SDL2pp::Renderer& renderer;
    std::unordered_map<std::string, SDL2pp::Texture> textures;
};

#endif
