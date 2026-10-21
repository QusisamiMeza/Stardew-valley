#ifndef MAP_H
#define MAP_H

#include <vector>
#include <string>
#include <cstdint>

#define MAP_HEIGHT 24
#define MAP_WIDTH 24

struct Tile {
    std::string ground;
    std::string object;      
    bool collidable = false;
};

struct Map {
    uint8_t height = MAP_HEIGHT;
    uint8_t width  = MAP_WIDTH;
    std::vector<std::vector<Tile>> tiles =
            std::vector<std::vector<Tile>>(MAP_HEIGHT, std::vector<Tile>(MAP_WIDTH));
};

#endif // MAP_H