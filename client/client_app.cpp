#include "client_app.h"
#include <iostream>
#include <string>
#include "../common/socket.h"

ClientApp::ClientApp(const char* hostname, const char* servername)
    : network(hostname,servername)
{
}

int ClientApp::run() {
    try {
        // TODO: Inicializar SDL (SDL_Init, ventana, renderer).

        bool is_running = true;
        network.start();

        while (is_running) {
            
            // TODO: 3a. Capturar eventos del usuario (SDL_PollEvent).
            
        }

        network.stop();

        // TODO: Limpiar recursos de SDL antes de salir.

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    } 
}