#ifndef CLIENT_APP_H
#define CLIENT_APP_H

#include <chrono>

#include "game/audio/audio_manager.h"
#include "game/input/input_router.h"
#include "game/render/game_renderer.h"
#include "launcher/launcherresult.h"
#include "network/client_network.h"

class ClientApp {
public:
    explicit ClientApp(ClientNetwork& network);

    // Corre el juego hasta que se cierra, devuelve el codigo de salida
    int run(const LauncherResult& result);

private:
    struct LatestState {
        WorldSnapshot snapshot{};
        Inventory inventory{};
        CommunityCenterStatus community{};
    };

    ClientNetwork& network;

    void add_input_layers(InputRouter& router, GameRenderer& game_renderer, AudioManager& audio,
                          const LatestState& state);
    void receive_updates(GameRenderer& game_renderer, LatestState& state);
    void handle_game_events(GameRenderer& game_renderer, AudioManager& audio);
    static void wait_next_frame(std::chrono::steady_clock::time_point& next_frame);
};

#endif
