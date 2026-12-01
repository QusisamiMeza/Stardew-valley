#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#include <string>
#include <unordered_map>

#include <SDL2pp/Font.hh>
#include <SDL2pp/SDL2pp.hh>
#include <SDL2pp/SDLTTF.hh>

class TextRenderer {
public:
    TextRenderer(SDL2pp::Renderer& renderer, const std::string& font_path, int point_size);

    // Dibuja text con (x, y) como esquina superior izquierda
    void draw(const std::string& text, int x, int y, SDL_Color color);

    // Ancho en pixeles de text
    int width_of(const std::string& text) const;

    // Dibuja text centrado en area
    void draw_centered(const std::string& text, const SDL2pp::Rect& area, SDL_Color color);

    // Alto en pixeles de una linea
    int height() const;

private:
    SDL2pp::Renderer& renderer;
    SDL2pp::SDLTTF ttf;
    SDL2pp::Font font;
    std::unordered_map<std::string, SDL2pp::Texture> cache;
};

#endif  // TEXT_RENDERER_H
