#include "text_renderer.h"

TextRenderer::TextRenderer(SDL2pp::Renderer& renderer, const std::string& font_path,
                           int point_size):
        renderer(renderer), ttf(), font(font_path, point_size) {}

int TextRenderer::width_of(const std::string& text) const { return font.GetSizeUTF8(text).x; }

void TextRenderer::draw(const std::string& text, int x, int y, SDL_Color color) {
    const std::string key = text + '#' + std::to_string(color.r) + ',' + std::to_string(color.g) +
                            ',' + std::to_string(color.b);

    auto it = cache.find(key);
    if (it == cache.end()) {
        SDL2pp::Surface surface = font.RenderUTF8_Solid(text, color);
        it = cache.emplace(key, SDL2pp::Texture(renderer, surface)).first;
    }
    renderer.Copy(it->second, SDL2pp::NullOpt, SDL2pp::Point(x, y));
}

int TextRenderer::height() const { return font.GetHeight(); }

void TextRenderer::draw_centered(const std::string& text, const SDL2pp::Rect& area,
                                 SDL_Color color) {
    draw(text, area.x + (area.w - width_of(text)) / 2, area.y + (area.h - height()) / 2, color);
}
