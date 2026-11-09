#ifndef INPUT_ROUTER_H
#define INPUT_ROUTER_H

#include <cstdint>
#include <memory>
#include <vector>

#include "input_layer.h"

class InputRouter {
public:
    enum class Result : std::uint8_t { continue_game, quit_application };

    // Agrega una capa al final de la fila: las que se agregan primero
    // tienen prioridad sobre las que se agregan después.
    void add_layer(std::unique_ptr<InputLayer> layer);

    // Lee los eventos pendientes de SDL y los reparte a las capas.
    Result process();

private:
    std::vector<std::unique_ptr<InputLayer>> layers;
};

#endif  // INPUT_ROUTER_H
