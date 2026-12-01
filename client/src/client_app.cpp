#include "client_app.h"

#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "game/input/bundle_input.h"
#include "game/input/chat_input.h"
#include "game/input/chest_input.h"
#include "game/input/day_end_input.h"
#include "game/input/gift_input.h"
#include "game/input/interact_input.h"
#include "game/input/settings_input.h"
#include "game/input/slot_input.h"
#include "game/input/victory_input.h"
#include "game/input/world_input.h"
#include "game/input/world_map_input.h"
#include "map/map_parser.h"

namespace {
constexpr std::chrono::milliseconds FRAME_DURATION(16);  // ~60 FPS
constexpr int WINDOW_W = 800;
constexpr int WINDOW_H = 600;
constexpr int AUDIO_CHUNK_SIZE = 2048;
}  // namespace

ClientApp::ClientApp(ClientNetwork& network): network(network) {}

int ClientApp::run(const LauncherResult& result) {
    try {
        const JoinResponse& join_res = *result.joinResponse;

        SDL2pp::SDL sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
        SDL2pp::Window window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              WINDOW_W, WINDOW_H, SDL_WINDOW_RESIZABLE);
        SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_ACCELERATED);
        SDL2pp::Mixer mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS,
                            AUDIO_CHUNK_SIZE);

        const Map map =
                MapParser().load(std::string(MAPS_PATH) + "/" + join_res.map_name + ".toml");
        GameRenderer game_renderer(renderer, map, join_res.map_name, join_res.assigned_player_id);
        AudioManager audio(mixer, map, join_res.assigned_player_id);

        network.start();

        LatestState state;
        InputRouter router(network);
        add_input_layers(router, game_renderer, audio, state);

        bool is_running = true;
        auto next_frame = std::chrono::steady_clock::now();
        while (is_running) {
            if (router.process() == InputRouter::Result::quit_application) {
                is_running = false;
            }
            if (!network.is_connected()) {
                std::cerr << "Se perdio la conexion con el servidor\n";
                is_running = false;
            }

            receive_updates(game_renderer, state);
            game_renderer.render(state.snapshot, state.inventory, state.community);
            audio.update(state.snapshot);
            handle_game_events(game_renderer, audio);

            wait_next_frame(next_frame);
        }
        network.stop();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    }
}

void ClientApp::add_input_layers(InputRouter& router, GameRenderer& game_renderer,
                                 AudioManager& audio, const LatestState& state) {
    router.add_layer(std::make_unique<VictoryInput>(game_renderer.victory()));
    router.add_layer(std::make_unique<DayEndInput>(network, game_renderer.day_end()));
    router.add_layer(std::make_unique<SettingsInput>(network, game_renderer.settings(), audio));
    router.add_layer(std::make_unique<WorldMapInput>(game_renderer.world_map()));
    router.add_layer(std::make_unique<BundleInput>(network, game_renderer, state.snapshot,
                                                   game_renderer.bundles()));
    router.add_layer(std::make_unique<ChestInput>(network, game_renderer, state.snapshot,
                                                  state.inventory, game_renderer.chest()));
    router.add_layer(std::make_unique<ChatInput>(network, game_renderer.chat()));
    router.add_layer(
            std::make_unique<GiftInput>(network, game_renderer, state.snapshot, state.inventory));
    router.add_layer(std::make_unique<SlotInput>(network, game_renderer, state.inventory));

    const Camera& camera = game_renderer.get_camera();
    router.add_layer(std::make_unique<InteractInput>(
            network, camera, [&game_renderer, &state](const WorldPoint& point) {
                return game_renderer.is_npc_at(state.snapshot, point);
            }));
    router.add_layer(std::make_unique<InteractInput>(
            network, camera, [&game_renderer, &state](const WorldPoint& point) {
                return game_renderer.is_animal_at(state.snapshot, point);
            }));
    router.add_layer(std::make_unique<InteractInput>(
            network, camera, [&game_renderer, &state](const WorldPoint& point) {
                return game_renderer.is_ready_crop_at(state.snapshot, point);
            }));
    router.add_layer(std::make_unique<WorldInput>(network, camera));
}

void ClientApp::receive_updates(GameRenderer& game_renderer, LatestState& state) {
    WorldSnapshot snapshot;
    while (network.try_pop_game_state(snapshot)) {
        state.snapshot = std::move(snapshot);
    }

    Inventory inventory;
    while (network.try_pop_inventory(inventory)) {
        state.inventory = std::move(inventory);
    }

    CommunityCenterStatus community;
    while (network.try_pop_community_status(community)) {
        state.community = std::move(community);
    }

    ChatMessage chat;
    while (network.try_pop_chat(chat)) {
        game_renderer.chat().add(chat);
    }

    MultiplayerStatus status;
    while (network.try_pop_multiplayer_status(status)) {
        game_renderer.settings().show_multiplayer_status(status);
    }

    ChestContents chest;
    while (network.try_pop_chest_contents(chest)) {
        game_renderer.chest().show(chest);
    }
}

void ClientApp::handle_game_events(GameRenderer& game_renderer, AudioManager& audio) {
    GameEvents events;
    while (network.try_pop_game_events(events)) {
        audio.play_sound_effects_for(events);
        for (const GameEvent& event: events.events) {
            if (event.type == GameEventType::GAME_WON) {
                game_renderer.victory().show();
            }
        }
    }
}

void ClientApp::wait_next_frame(std::chrono::steady_clock::time_point& next_frame) {
    next_frame += FRAME_DURATION;
    const auto now = std::chrono::steady_clock::now();
    if (now < next_frame) {
        std::this_thread::sleep_until(next_frame);
    } else {
        next_frame = now;
    }
}
