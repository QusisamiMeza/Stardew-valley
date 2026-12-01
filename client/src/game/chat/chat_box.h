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

    // Agrega un mensaje al historial con el formato y color de su tipo
    void add(const ChatMessage& message);
    // Dibuja el historial y el texto que se esta escribiendo
    void draw(SDL2pp::Renderer& renderer);

    // Muestra el campo para escribir
    void open();
    // Oculta el campo para escribir
    void close();
    // true mientras el jugador esta escribiendo
    bool is_open() const;

    // Agrega texto al final del borrador
    void append(const std::string& text);
    // Borra el ultimo caracter del borrador
    void erase_last();
    // Devuelve el borrador y lo deja vacio
    std::string take_draft();
    // true si el punto cae dentro del chat
    bool contains(int x, int y) const;
    // Desplaza el historial segun los pasos de la rueda del mouse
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
