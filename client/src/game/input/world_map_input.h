#ifndef WORLD_MAP_INPUT_H
#define WORLD_MAP_INPUT_H

#include "../world_map/world_map_panel.h"

#include "input_layer.h"

class WorldMapInput: public InputLayer {
public:
    explicit WorldMapInput(WorldMapPanel& panel);

    // Abre y cierra el mapa del mundo, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;
    // true mientras el mapa esta abierto
    bool captures_keyboard() const override;

private:
    WorldMapPanel& panel;

    bool try_open(const SDL_Event& event);
    bool handle_open(const SDL_Event& event);
};

#endif  // WORLD_MAP_INPUT_H
