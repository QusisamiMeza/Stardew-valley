#include "client_app.h"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>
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

        //para probar..
        for (int i = 0; i < 5; ++i) {
            network.send_command_move(MoveInput{1.0f, 0.0f});
            std::this_thread::sleep_for(std::chrono::milliseconds(100));

            WorldSnapshot snapshot;
            while (network.try_pop_game_state(snapshot)) {
                std::cout << "Recibi snapshot - tick " << snapshot.current_tick << "\n";
            }
        }

        network.stop();

        // TODO: Limpiar recursos de SDL antes de salir.

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    } 
}