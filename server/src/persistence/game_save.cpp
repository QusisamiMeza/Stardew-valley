#include "game_save.h"

bool GameSave::has_user(const std::string& username) const {
    if (username.empty()) {
        return false;
    }
    if (!owner_username.empty() && owner_username == username) {
        return true;
    }
    // cppcheck-suppress useStlAlgorithm
    for (const auto& player: players) {
        if (player.username == username) {
            return true;
        }
    }
    return false;
}

std::string GameSave::player_name_for(const std::string& username) const {
    if (username.empty()) {
        return "";
    }
    // cppcheck-suppress useStlAlgorithm
    for (const auto& player: players) {
        // cppcheck-suppress useStlAlgorithm
        if (player.username == username) {
            return player.name;
        }
    }
    if (!owner_username.empty() && owner_username == username) {
        return owner_name;
    }
    return "";
}

PlayerAppearance GameSave::player_appearance_for(const std::string& username) const {
    if (username.empty()) {
        return PlayerAppearance{};
    }
    // cppcheck-suppress useStlAlgorithm
    for (const auto& player: players) {
        // cppcheck-suppress useStlAlgorithm
        if (player.username == username) {
            return player.appearance;
        }
    }
    if (!owner_username.empty() && owner_username == username) {
        return owner_appearance;
    }
    return PlayerAppearance{};
}
