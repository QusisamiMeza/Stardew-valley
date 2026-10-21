#ifndef MAP_H
#define MAP_H

#include <vector>
#include <string>
#include <cstdint>

#define MAP_HEIGHT 24
#define MAP_WIDTH 24

struct Tile {
    std::string path;         
    bool collidable = false;
};

struct Map {
    uint8_t height = MAP_HEIGHT;
    uint8_t width  = MAP_WIDTH;
    std::vector<std::vector<Tile>> tiles;
};

#endif // MAP_H