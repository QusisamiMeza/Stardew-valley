#include "client_app.h"

#include <iostream>
#include <memory>
#include <string>
#include <utility>

#include <SDL2pp/SDL2pp.hh>

#include "game/audio/audio_manager.h"
#include "game/input/animal_input.h"
#include "game/input/bundle_input.h"
#include "game/input/chat_input.h"
#include "game/input/chest_input.h"
#include "game/input/crop_input.h"
#include "game/input/day_end_input.h"
#include "game/input/gift_input.h"
#include "game/input/input_router.h"
#include "game/input/npc_input.h"
#include "game/input/settings_input.h"
#include "game/input/slot_input.h"
#include "game/input/victory_input.h"
#include "game/input/world_input.h"
#include "game/input/world_map_input.h"
#include "game/render/game_renderer.h"
#include "map/map_parser.h"

ClientApp::ClientApp(ClientNetwork& network): network(network) {}

int ClientApp::run(const LauncherResult& result) {
    try {
        const JoinResponse& join_res = *result.joinResponse;

        SDL2pp::SDL sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
        SDL2pp::Window window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800,
                              600, SDL_WINDOW_RESIZABLE);
        SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_ACCELERATED);
        SDL2pp::Mixer mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 2048);

        const Map map =
                MapParser().load(std::string(MAPS_PATH) + "/" + join_res.map_name + ".toml");
        GameRenderer game_renderer(renderer, map, join_res.map_name, join_res.assigned_player_id);
        AudioManager audio(mixer, map, join_res.assigned_player_id);

        bool is_running = true;
        network.start();

        WorldSnapshot last_snapshot{};
        Inventory last_inventory{};
        CommunityCenterStatus last_community{};

        InputRouter router(network);
        router.add_layer(std::make_unique<VictoryInput>(game_renderer.victory()));
        router.add_layer(std::make_unique<DayEndInput>(network, game_renderer.day_end()));
        router.add_layer(std::make_unique<SettingsInput>(network, game_renderer.settings(), audio));
        router.add_layer(std::make_unique<WorldMapInput>(game_renderer.world_map()));
        router.add_layer(std::make_unique<BundleInput>(network, game_renderer, last_snapshot,
                                                       game_renderer.bundles()));
        router.add_layer(std::make_unique<ChestInput>(network, game_renderer, last_snapshot,
                                                      last_inventory, game_renderer.chest()));
        router.add_layer(std::make_unique<ChatInput>(network, game_renderer.chat()));
        router.add_layer(
                std::make_unique<GiftInput>(network, game_renderer, last_snapshot, last_inventory));
        router.add_layer(std::make_unique<SlotInput>(network, game_renderer, last_inventory));
        router.add_layer(std::make_unique<NpcInput>(network, game_renderer, last_snapshot));
        router.add_layer(std::make_unique<AnimalInput>(network, game_renderer, last_snapshot));
        router.add_layer(std::make_unique<CropInput>(network, game_renderer, last_snapshot));
        router.add_layer(std::make_unique<WorldInput>(network, game_renderer.get_camera()));

        while (is_running) {
            if (router.process() == InputRouter::Result::quit_application) {
                is_running = false;
            }

            if (!network.is_connected()) {
                std::cerr << "Se perdio la conexion con el servidor\n";
                is_running = false;
            }

            WorldSnapshot snapshot;
            while (network.try_pop_game_state(snapshot)) {
                last_snapshot = std::move(snapshot);
            }

            Inventory inventory;
            while (network.try_pop_inventory(inventory)) {
                last_inventory = std::move(inventory);
            }

            CommunityCenterStatus community;
            while (network.try_pop_community_status(community)) {
                last_community = std::move(community);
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

            game_renderer.render(last_snapshot, last_inventory, last_community);
            audio.update(last_snapshot);

            GameEvents events;
            while (network.try_pop_game_events(events)) {
                audio.play_sound_effects_for(events);
                game_renderer.fainted().apply(events);
                for (const GameEvent& event: events.events) {
                    if (event.type == GameEventType::GAME_WON) {
                        game_renderer.victory().show();
                    }
                }
            }

            SDL_Delay(16);
        }
        network.stop();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error en el cliente: " << e.what() << '\n';
        return 1;
    }
}
