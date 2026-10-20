#include "client_app.h"
#include <iostream>
#include <SDL2pp/SDL2pp.hh>

ClientApp::ClientApp(const char* hostname, const char* servername)
    : network(hostname,servername)
{
}

int ClientApp::run() {
    try {
        
        SDL2pp::SDL sdl(SDL_INIT_VIDEO);
        SDL2pp::Window window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800,600, SDL_WINDOW_RESIZABLE);
        SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_ACCELERATED);

        bool is_running = true;
        network.start();

        while (is_running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT) {
                    is_running = false;
                }
            }

            renderer.SetDrawColor(0, 0, 0, 255);
            renderer.Clear();
            renderer.Present();

            SDL_Delay(16); //aprox 60FPS
        }
        network.stop();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    } 
}