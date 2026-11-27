#include "chat_input.h"

#include <string>

namespace {
bool is_enter(SDL_Keycode key) { return key == SDLK_RETURN || key == SDLK_KP_ENTER; }
}  // namespace

ChatInput::ChatInput(ClientNetwork& network, ChatBox& chat): network(network), chat(chat) {
    key_handlers[SDLK_RETURN] = [this]() { submit(); };
    key_handlers[SDLK_KP_ENTER] = [this]() { submit(); };
    key_handlers[SDLK_ESCAPE] = [this]() { cancel(); };
    key_handlers[SDLK_BACKSPACE] = [this]() { this->chat.erase_last(); };
}

bool ChatInput::captures_keyboard() const { return chat.is_open(); }

bool ChatInput::handle_event(const SDL_Event& event) {

    if (event.type == SDL_MOUSEWHEEL) {
        return try_scroll(event);
    }

    if (!chat.is_open()) {
        return try_open(event);
    }

    if (event.type == SDL_TEXTINPUT) {
        chat.append(event.text.text);
        return true;
    }

    if (event.type == SDL_KEYDOWN) {
        const SDL_Keycode key = event.key.keysym.sym;
        if (event.key.repeat && key != SDLK_BACKSPACE) {
            return true;
        }
        const auto it = key_handlers.find(key);
        if (it != key_handlers.end()) {
            it->second();
        }
        return true;
    }

    return event.type == SDL_KEYUP;
}

bool ChatInput::try_open(const SDL_Event& event) {
    if (event.type != SDL_KEYDOWN || event.key.repeat || !is_enter(event.key.keysym.sym)) {
        return false;
    }
    chat.open();
    SDL_StartTextInput();
    return true;
}

void ChatInput::submit() {
    const std::string text = chat.take_draft();
    cancel();

    if (const std::optional<Cheat> cheat = cheat_parser.parse(text)) {
        network.send_cheat(*cheat);
        return;
    }

    const std::optional<ChatMessage> message = parser.parse(text);
    if (message) {
        network.send_chat(*message);
    }
}

void ChatInput::cancel() {
    chat.close();
    SDL_StopTextInput();
}

bool ChatInput::try_scroll(const SDL_Event& event) {
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    if (!chat.contains(x, y)) {
        return false;
    }
    chat.scroll(event.wheel.y);
    return true;
}
