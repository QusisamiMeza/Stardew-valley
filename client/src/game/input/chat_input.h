#ifndef CHAT_INPUT_H
#define CHAT_INPUT_H

#include <functional>
#include <map>

#include "../../network/client_network.h"
#include "../chat/chat_box.h"
#include "../chat/chat_parser.h"
#include "../chat/cheat_parser.h"

#include "input_layer.h"

class ChatInput: public InputLayer {
public:
    ChatInput(ClientNetwork& network, ChatBox& chat);

    // Abre el chat con Enter, escribe y envia, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;
    // true mientras se escribe en el chat
    bool captures_keyboard() const override;
    // Desplaza el chat si el mouse esta encima, true si lo hizo
    bool try_scroll(const SDL_Event& event);

private:
    ClientNetwork& network;
    ChatBox& chat;
    std::map<SDL_Keycode, std::function<void()>> key_handlers;
    ChatParser parser;
    CheatParser cheat_parser;

    bool try_open(const SDL_Event& event);
    void submit();
    void cancel();
};

#endif  // CHAT_INPUT_H
