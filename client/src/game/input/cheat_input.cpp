#include "cheat_input.h"

CheatInput::CheatInput(ClientNetwork& network):
        network(network),
        bindings{
                {SDLK_F1, Cheat{CheatType::SET_HEALTH, 100}},
                {SDLK_F2, Cheat{CheatType::SET_ENERGY, 270}},
                {SDLK_F3, Cheat{CheatType::ADD_GOLD, 1000}},
                {SDLK_F4, Cheat{CheatType::COMPLETE_ALL_BUNDLES, 0}},
                {SDLK_F5, Cheat{CheatType::ADVANCE_DUNGEON_LEVEL, 1}},
                {SDLK_F6, Cheat{CheatType::WATER_ALL_CROPS, 0}},
                {SDLK_F7, Cheat{CheatType::FEED_ALL_ANIMALS, 0}},
        } {}

bool CheatInput::handle_event(const SDL_Event& event) {
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return false;
    }

    const auto binding = bindings.find(event.key.keysym.sym);
    if (binding == bindings.end()) {
        return false;
    }

    network.send_cheat(binding->second);
    return true;
}
