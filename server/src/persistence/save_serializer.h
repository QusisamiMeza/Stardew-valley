#ifndef SAVE_SERIALIZER_H
#define SAVE_SERIALIZER_H

#include <string>

#include "game_save.h"

class SaveSerializer {
public:
    SaveSerializer() = default;

    std::string serialize(const GameSave& save) const;
    GameSave deserialize(const std::string& toml_content) const;

    SaveSerializer(const SaveSerializer&) = delete;
    SaveSerializer& operator=(const SaveSerializer&) = delete;
};

#endif  // SAVE_SERIALIZER_H
