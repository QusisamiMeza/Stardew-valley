#ifndef WORLD_INFO_H
#define WORLD_INFO_H

#include <string>
#include <vector>

struct WorldInfo {
    std::string map_id;
    std::string display_name;
};

struct ListWorlds {};

struct WorldList {
    std::vector<WorldInfo> worlds;
};

#endif  // WORLD_INFO_H
