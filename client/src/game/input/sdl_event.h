#ifndef SDL_EVENT_H
#define SDL_EVENT_H

#include <SDL2/SDL.h>

class SdlEvent {
public:
    explicit SdlEvent(const SDL_Event& event);

    bool is_left_click() const;
    // Incluye las repeticiones por mantener la tecla
    bool is_key_down(SDL_Keycode key) const;
    // Solo la primera pulsación
    bool is_key_press(SDL_Keycode key) const;
    // Teclado o click: lo que un panel abierto no deja pasar al mundo
    bool is_ui_input() const;
    // Posición del click
    int x() const;
    int y() const;

    // Cierra el juego como si se cerrara la ventana
    static void request_quit();

private:
    const SDL_Event& event;
};

#endif  // SDL_EVENT_H
