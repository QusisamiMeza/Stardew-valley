#include "tile.h"

#include <map>
#include <stdexcept>

const std::map<TileLayer, const char*> TILE_LAYER_NAMES = {
        {TileLayer::BACKGROUND, "ground"},
        {TileLayer::WALL, "wall"},
        {TileLayer::DECORATION, "decoration"},
        {TileLayer::FOREGROUND, "object"},
};

const std::map<std::string, TileLayer> TILE_LAYER_BY_NAME = {
        {"ground", TileLayer::BACKGROUND},
        {"wall", TileLayer::WALL},
        {"decoration", TileLayer::DECORATION},
        {"object", TileLayer::FOREGROUND},
};

Tile default_tile_def() { return Tile{"ground", TileLayer::BACKGROUND, false, "", ".."}; }

const char* tile_layer_name(TileLayer layer) {
    auto it = TILE_LAYER_NAMES.find(layer);
    if (it != TILE_LAYER_NAMES.end()) {
        return it->second;
    }

    throw std::invalid_argument("TileLayer: La capa no es una de las permitidas para cada celda");
}

bool tile_layer_from_name(const std::string& name, TileLayer& layer) {
    if (name.empty()) {
        layer = TileLayer::BACKGROUND;
        return true;
    }

    auto it = TILE_LAYER_BY_NAME.find(name);
    if (it != TILE_LAYER_BY_NAME.end()) {
        layer = it->second;
        return true;
    }

    return false;
}
