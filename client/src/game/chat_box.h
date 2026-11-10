#ifndef CHAT_BOX_H
#define CHAT_BOX_H

#include <deque>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "messages/chat_message.h"

#include "text_renderer.h"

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

private:
    struct Line {
        std::string text;
        SDL_Color color;
    };

    TextRenderer& text_renderer;
    std::deque<Line> lines;
    std::string draft;
    bool opened = false;

    void draw_input(int x, int y);
};

#endif  // CHAT_BOX_H
