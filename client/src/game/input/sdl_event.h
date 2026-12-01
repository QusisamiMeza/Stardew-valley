#ifndef SDL_EVENT_H
#define SDL_EVENT_H

#include <SDL2/SDL.h>

class SdlEvent {
public:
    explicit SdlEvent(const SDL_Event& event);

    // true si es un click izquierdo
    bool is_left_click() const;
    // Tecla key apretada, incluye las repeticiones por mantenerla
    bool is_key_down(SDL_Keycode key) const;
    // Tecla key apretada, solo la primera pulsacion
    bool is_key_press(SDL_Keycode key) const;
    // Teclado o click, lo que un panel abierto no deja pasar al mundo
    bool is_ui_input() const;
    // Coordenada x del click en pantalla
    int x() const;
    // Coordenada y del click en pantalla
    int y() const;

    // Cierra el juego como si se cerrara la ventana
    static void request_quit();

private:
    const SDL_Event& event;
};

#endif  // SDL_EVENT_H
