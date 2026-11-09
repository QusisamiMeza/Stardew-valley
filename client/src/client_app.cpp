#include "client_app.h"

#include <iostream>
#include <string>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "game/game_input_handler.h"
#include "game/game_renderer.h"
#include "map/map_parser.h"

// Cantidad de slots del inventario. Duplica el INVENTORY_SIZE del server
// porque ese vive en server/game/player.h y el cliente no lo puede incluir.
// Deberia salir de la config compartida.
constexpr uint8_t INVENTORY_SLOTS = 9;

ClientApp::ClientApp(ClientNetwork& network): network(network) {}

int ClientApp::run(const LauncherResult& result) {
    try {
        const JoinResponse& join_res = *result.joinResponse;

        std::cout << "=======================================================\n"
                  << "PARTIDA INICIADA CON ÉXITO\n"
                  << "CÓDIGO DE INVITACIÓN MULTIPLAYER: " << join_res.game_code << '\n'
                  << "(Comparte este código para que otros jugadores se unan)\n"
                  << "=======================================================\n";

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
        Inventory last_inventory{};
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

            Inventory inventory;
            while (network.try_pop_inventory(inventory)) {
                last_inventory = std::move(inventory);
            }

            game_renderer.render(last_snapshot, last_inventory);
            SDL_Delay(16);  // aprox 60FPS
        }
        network.stop();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    }
}
