#include "client_app.h"
#include <iostream>
#include <SDL2pp/SDL2pp.hh>
#include "game/game_renderer.h"
#include "game/game_input_handler.h"

ClientApp::ClientApp(const char* hostname, const char* servername)
    : network(hostname,servername)
{
}

int ClientApp::run() {
    try {

        SDL2pp::SDL sdl(SDL_INIT_VIDEO);
        SDL2pp::Window window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800,600, SDL_WINDOW_RESIZABLE);
        SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_ACCELERATED);
        GameRenderer game_renderer(renderer);

        bool is_running = true;
        network.start();

        WorldSnapshot last_snapshot{};
        GameInputHandler input;

        while (is_running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT) {
                    is_running = false;
                }
            }

            MoveInput move;
            if (input.move_changed(move)) {
                network.send_command_move(move);
            }

            WorldSnapshot snapshot;
            while (network.try_pop_game_state(snapshot)) {
                last_snapshot = std::move(snapshot);
            }

            game_renderer.render(last_snapshot);
            SDL_Delay(16); //aprox 60FPS
        }
        network.stop();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    } 
}