#ifndef CHAT_BOX_H
#define CHAT_BOX_H

#include <deque>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../render/text_renderer.h"
#include "messages/chat_message.h"

class ChatBox {
public:
    explicit ChatBox(TextRenderer& text_renderer);

    void add(const ChatMessage& message);
    void draw(SDL2pp::Renderer& renderer);

    void open();
    void close();
    bool is_open() const;

    void append(const std::string& text);
    void erase_last();
    std::string take_draft();
    bool contains(int x, int y) const;
    void scroll(int steps);

private:
    struct Line {
        std::string text;
        SDL_Color color;
    };

    TextRenderer& text_renderer;
    std::deque<Line> lines;
    std::string draft;
    bool opened = false;
    std::size_t scroll_offset = 0;

    void draw_input(int x, int y);
    std::size_t max_scroll() const;
    int box_height() const;
    void draw_scrollbar(SDL2pp::Renderer& renderer) const;
};

#endif  // CHAT_BOX_H
