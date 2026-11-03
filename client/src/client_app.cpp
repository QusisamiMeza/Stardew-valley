#include "client_app.h"

#include <iostream>
#include <string>
#include <utility>

#include <SDL2pp/SDL2pp.hh>
#include <unistd.h>

#include "game/game_input_handler.h"
#include "game/game_renderer.h"
#include "map/map_parser.h"

// Cantidad de slots del inventario. Duplica el INVENTORY_SIZE del server
// porque ese vive en server/game/player.h y el cliente no lo puede incluir.
// Deberia salir de la config compartida.
constexpr uint8_t INVENTORY_SLOTS = 9;

ClientApp::ClientApp(const char* hostname, const char* servername): network(hostname, servername) {}

int ClientApp::run() {
    try {
        std::string player_name = "Player_" + std::to_string(getpid() % 10000);
        const std::string match_name = "partida_1";

        JoinResponse join_res = network.create_game(CreateGame{
                .player_name = player_name, .game_name = match_name, .map_name = "default"});

        if (join_res.status != JoinStatus::SUCCESS) {
            join_res = network.join_game(
                    JoinGame{.player_name = player_name, .game_code = match_name});
        }

        if (join_res.status != JoinStatus::SUCCESS) {
            std::cerr << "No se pudo ingresar a la partida. Status: "
                      << static_cast<int>(join_res.status) << '\n';
            return 1;
        }

        std::cout << "Conectado a la partida '" << join_res.game_code
                  << "' con ID de jugador: " << join_res.assigned_player_id << '\n';

        SDL2pp::SDL sdl(SDL_INIT_VIDEO);
        SDL2pp::Window window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800,
                              600, SDL_WINDOW_RESIZABLE);
        SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_ACCELERATED);

        const Map map =
                MapParser().load(std::string(MAPS_PATH) + "/" + join_res.map_name + ".toml");
        GameRenderer game_renderer(renderer, map, join_res.assigned_player_id);

        bool is_running = true;
        network.start();

        WorldSnapshot last_snapshot{};
        GameInputHandler input;


        // Los campos de posicion van en cero a proposito: el server resuelve
        // solo sobre que celda actua segun la posicion y el facing del personaje
        // del cliente, este último no se la dice.
        for (uint8_t slot = 0; slot < INVENTORY_SLOTS; ++slot) {
            input.bind_action(SDLK_1 + slot, [this, slot]() {
                network.send_action(Action{.type = ActionType::SELECT_SLOT,
                                           .target_x = 0.0f,
                                           .target_y = 0.0f,
                                           .target_entity_id = 0,
                                           .item_slot = slot});
            });
        }

        input.bind_mouse_action(SDL_BUTTON_LEFT, [this]() {
            network.send_action(Action{.type = ActionType::USE_TOOL,
                                       .target_x = 0.0f,
                                       .target_y = 0.0f,
                                       .target_entity_id = 0,
                                       .item_slot = 0});
        });

        while (is_running) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT) {
                    is_running = false;
                }
                input.handle_event(event);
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
            SDL_Delay(16);  // aprox 60FPS
        }
        network.stop();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    }
}
